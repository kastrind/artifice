#include "EditorWebServer.h"

#include <algorithm>
#include <cmath>
#include <cerrno>
#include <cstdint>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {

std::string readFile(const std::filesystem::path& path)
{
	std::ifstream input(path, std::ios::binary);
	if (!input.is_open()) return "";
	return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

std::string jsonEscape(const std::string& value)
{
	std::ostringstream escaped;
	for (unsigned char character : value)
	{
		switch (character)
		{
			case '"': escaped << "\\\""; break;
			case '\\': escaped << "\\\\"; break;
			case '\b': escaped << "\\b"; break;
			case '\f': escaped << "\\f"; break;
			case '\n': escaped << "\\n"; break;
			case '\r': escaped << "\\r"; break;
			case '\t': escaped << "\\t"; break;
			default:
				if (character < 0x20) escaped << "\\u00" << std::hex << (int)character << std::dec;
				else escaped << character;
		}
	}
	return escaped.str();
}

// NaN and infinity are invalid JSON, so degenerate transforms serialize as zero.
float jsonFloat(float value)
{
	return std::isfinite(value) ? value : 0.0f;
}

std::size_t findJsonValue(const std::string& json, const std::string& key)
{
	for (std::size_t position = 0; position < json.size(); ++position)
	{
		if (json[position] != '"') continue;
		std::size_t start = ++position;
		while (position < json.size() && json[position] != '"')
		{
			if (json[position] == '\\' && position + 1 < json.size()) ++position;
			++position;
		}
		if (position >= json.size()) break;
		std::size_t next = json.find_first_not_of(" \t\r\n", position + 1);
		if (next != std::string::npos && json[next] == ':' && json.compare(start, position - start, key) == 0)
			return json.find_first_not_of(" \t\r\n", next + 1);
	}
	return std::string::npos;
}

float extractJsonFloat(const std::string& json, const std::string& key, float fallback)
{
	std::size_t valuePosition = findJsonValue(json, key);
	if (valuePosition == std::string::npos) return fallback;
	try { return std::stof(json.substr(valuePosition)); } catch (...) { return fallback; }
}

uint64_t extractJsonUint64(const std::string& json, const std::string& key)
{
	std::size_t valuePosition = findJsonValue(json, key);
	if (valuePosition == std::string::npos) return 0;
	if (json[valuePosition] == '"') ++valuePosition;
	return std::strtoull(json.c_str() + valuePosition, nullptr, 10);
}

unsigned int extractJsonUnsigned(const std::string& json, const std::string& key, unsigned int fallback)
{
	return static_cast<unsigned int>(extractJsonFloat(json, key, static_cast<float>(fallback)));
}

bool extractJsonBool(const std::string& json, const std::string& key, bool fallback)
{
	std::size_t valuePosition = findJsonValue(json, key);
	if (valuePosition == std::string::npos) return fallback;
	std::string rest = json.substr(valuePosition);
	if (rest.find("true") == 0) return true;
	if (rest.find("false") == 0) return false;
	return fallback;
}

std::string extractJsonString(const std::string& json, const std::string& key)
{
	std::size_t valuePosition = findJsonValue(json, key);
	if (valuePosition == std::string::npos || json[valuePosition] != '"') return "";
	std::size_t current = valuePosition + 1;
	std::string value;
	while (current < json.size())
	{
		char character = json[current++];
		if (character == '\\' && current < json.size())
		{
			char escaped = json[current++];
			if (escaped == 'n') value += '\n';
			else if (escaped == 'r') value += '\r';
			else if (escaped == 't') value += '\t';
			else value += escaped;
		}
		else if (character == '"') break;
		else value += character;
	}
	return value;
}

std::string urlDecode(const std::string& value)
{
	std::string decoded;
	char hex[3] = {0};
	for (std::size_t index = 0; index < value.size(); ++index)
	{
		if (value[index] == '%' && index + 2 < value.size())
		{
			hex[0] = value[index + 1];
			hex[1] = value[index + 2];
			decoded += static_cast<char>(std::strtol(hex, nullptr, 16));
			index += 2;
		}
		else if (value[index] == '+') decoded += ' ';
		else decoded += value[index];
	}
	return decoded;
}

std::string mimeType(const std::filesystem::path& path)
{
	std::string extension = path.extension().string();
	std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	if (extension == ".png") return "image/png";
	if (extension == ".jpg" || extension == ".jpeg") return "image/jpeg";
	if (extension == ".gif") return "image/gif";
	if (extension == ".webp") return "image/webp";
	if (extension == ".css") return "text/css";
	if (extension == ".js") return "application/javascript";
	if (extension == ".html") return "text/html";
	return "application/octet-stream";
}

void sendResponse(int socket, int statusCode, const std::string& statusText,
	const std::string& contentType, const std::string& body)
{
	std::ostringstream response;
	response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
		<< "Content-Type: " << contentType << "\r\n"
		<< "Content-Length: " << body.size() << "\r\n"
		<< "Cache-Control: no-store\r\n"
		<< "Connection: close\r\n\r\n"
		<< body;
	std::string responseText = response.str();
	send(socket, responseText.data(), responseText.size(), 0);
}

}

EditorWebServer::EditorWebServer(unsigned short port, std::string assetsPath, std::string levelsPath, std::string modelsPath)
	: port(port), assetsPath(std::move(assetsPath)), levelsPath(std::move(levelsPath)), modelsPath(std::move(modelsPath))
{
	if (this->modelsPath.empty()) this->modelsPath = (std::filesystem::path(this->assetsPath) / "compoundModels").string();
}

EditorWebServer::~EditorWebServer()
{
	stop();
	if (consoleBuffer)
	{
		std::cout.rdbuf(originalCoutBuffer);
		delete consoleBuffer;
		consoleBuffer = nullptr;
	}
}

void EditorWebServer::captureConsole(std::size_t capacity)
{
	std::lock_guard<std::mutex> lock(consoleMutex);
	consoleCapacity = capacity;
	if (consoleBuffer) return; // already capturing
	originalCoutBuffer = std::cout.rdbuf();
	consoleBuffer = new EditorConsoleBuffer(originalCoutBuffer, consoleLines, consoleMutex, droppedLines, consoleCapacity);
	std::cout.rdbuf(consoleBuffer);
}

std::pair<std::vector<std::string>, std::size_t> EditorWebServer::getConsoleLines(std::size_t after) const
{
	std::lock_guard<std::mutex> lock(consoleMutex);
	if (after < droppedLines) after = droppedLines;
	std::vector<std::string> result;
	for (std::size_t index = after - droppedLines; index < consoleLines.size(); ++index) result.push_back(consoleLines[index]);
	return {result, droppedLines + consoleLines.size()};
}

bool EditorWebServer::start()
{
	if (running) return true;
	captureConsole(); // mirror std::cout into the WebUI console from the start
	listenSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (listenSocket < 0) return false;

	int reuseAddress = 1;
	setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &reuseAddress, sizeof(reuseAddress));

	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	bool bound = false;
	for (unsigned int attempt = 0; attempt < 32 && static_cast<unsigned int>(port) + attempt <= 65535; ++attempt)
	{
		address.sin_port = htons(port == 0 ? 0 : port + attempt);
		if (bind(listenSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0) { bound = true; break; }
		if (errno != EADDRINUSE || port == 0) break;
	}
	if (!bound)
	{
		close(listenSocket);
		listenSocket = -1;
		return false;
	}
	socklen_t addressLength = sizeof(address);
	if (getsockname(listenSocket, reinterpret_cast<sockaddr*>(&address), &addressLength) != 0)
	{
		close(listenSocket);
		listenSocket = -1;
		return false;
	}
	port = ntohs(address.sin_port);
	if (listen(listenSocket, 8) < 0)
	{
		close(listenSocket);
		listenSocket = -1;
		return false;
	}

	running = true;
	serverThread = std::thread(&EditorWebServer::serveLoop, this);
	return true;
}

unsigned short EditorWebServer::getPort() const
{
	return port;
}

void EditorWebServer::stop()
{
	if (!running.exchange(false)) return;
	if (listenSocket >= 0)
	{
		shutdown(listenSocket, SHUT_RDWR);
		close(listenSocket);
		listenSocket = -1;
	}
	if (serverThread.joinable()) serverThread.join();
}

void EditorWebServer::serveLoop()
{
	while (running)
	{
		pollfd descriptor{listenSocket, POLLIN, 0};
		int result = poll(&descriptor, 1, 250);
		if (result <= 0) continue;
		int clientSocket = accept(listenSocket, nullptr, nullptr);
		if (clientSocket >= 0) handleClient(clientSocket);
	}
}

bool EditorWebServer::getSelections(std::string& side, std::string& front, std::string& back) const
{
	std::lock_guard<std::mutex> lock(selectionsMutex);
	if (sideSelection.empty() && frontSelection.empty() && backSelection.empty()) return false;
	side = sideSelection;
	front = frontSelection;
	back = backSelection;
	return true;
}

bool EditorWebServer::getControls(EditorControls& controlsOut)
{
	std::lock_guard<std::mutex> lock(selectionsMutex);
	if (!controlsReceived) return false;
	controlsOut = controls;
	controls.changed.clear();
	controlsReceived = false;
	return true;
}

bool EditorWebServer::consumeAction(EditorAction& action)
{
	std::lock_guard<std::mutex> lock(selectionsMutex);
	if (pendingActions.empty()) return false;
	action = pendingActions.front();
	pendingActions.pop_front();
	return true;
}

void EditorWebServer::setWheelState(const EditorWheelState& state)
{
	std::lock_guard<std::mutex> lock(selectionsMutex);
	wheelState = state;
}

EditorWheelState EditorWebServer::getWheelState() const
{
	std::lock_guard<std::mutex> lock(selectionsMutex);
	return wheelState;
}

void EditorWebServer::handleClient(int clientSocket)
{
	std::string request;
	char buffer[4096];
	size_t contentLength = 0;
	while (true)
	{
		ssize_t received = recv(clientSocket, buffer, sizeof(buffer), 0);
		if (received <= 0) break;
		request.append(buffer, received);
		std::size_t headerEnd = request.find("\r\n\r\n");
		if (headerEnd != std::string::npos)
		{
			std::string headers = request.substr(0, headerEnd);
			std::size_t lengthMarker = headers.find("Content-Length:");
			if (lengthMarker != std::string::npos)
			{
				lengthMarker += 15;
				std::size_t end = headers.find("\r\n", lengthMarker);
				contentLength = std::stoul(headers.substr(lengthMarker, end - lengthMarker));
			}
			if (request.size() >= headerEnd + 4 + contentLength) break;
		}
		if (request.size() > 65536) break;
	}

	std::istringstream requestStream(request);
	std::string method;
	std::string path;
	requestStream >> method >> path;
	std::string body;
	std::size_t headerEnd = request.find("\r\n\r\n");
	if (headerEnd != std::string::npos) body = request.substr(headerEnd + 4);

	if (method == "GET" && (path == "/" || path == "/editor" || path == "/editor/"))
	{
		sendResponse(clientSocket, 200, "OK", "text/html", readFile("editor/index.html"));
	}
	else if (method == "GET" && path == "/editor/styles.css")
	{
		sendResponse(clientSocket, 200, "OK", "text/css", readFile("editor/styles.css"));
	}
	else if (method == "GET" && path == "/editor/editor.js")
	{
		sendResponse(clientSocket, 200, "OK", "application/javascript", readFile("editor/editor.js"));
	}
	else if (method == "GET" && path == "/api/textures")
	{
		std::vector<std::string> textures;
		std::filesystem::path textureDirectory = std::filesystem::path(assetsPath) / "textures";
		std::error_code error;
		if (std::filesystem::is_directory(textureDirectory, error))
		{
			for (const auto& entry : std::filesystem::directory_iterator(textureDirectory, error))
			{
				if (entry.is_regular_file()) textures.push_back(entry.path().filename().string());
			}
		}
		std::sort(textures.begin(), textures.end());
		std::ostringstream json;
		json << "[";
		for (std::size_t index = 0; index < textures.size(); ++index)
		{
			if (index > 0) json << ',';
			json << '"' << jsonEscape(textures[index]) << '"';
		}
		json << ']';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/cubemaps")
	{
		std::vector<std::string> names;
		std::filesystem::path directory = std::filesystem::path(assetsPath) / "cubemaps";
		std::error_code error;
		if (std::filesystem::is_directory(directory, error))
		{
			for (const auto& entry : std::filesystem::directory_iterator(directory, error))
			{
				if (entry.is_directory()) names.push_back(entry.path().filename().string());
			}
		}
		std::sort(names.begin(), names.end());
		std::ostringstream json;
		json << '[';
		for (std::size_t index = 0; index < names.size(); ++index)
		{
			if (index > 0) json << ',';
			json << '"' << jsonEscape(names[index]) << '"';
		}
		json << ']';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/compound-models")
	{
		std::vector<std::string> names;
		std::filesystem::path directory = std::filesystem::path(assetsPath) / "compoundModels";
		std::error_code error;
		if (std::filesystem::is_directory(directory, error))
		{
			for (const auto& entry : std::filesystem::directory_iterator(directory, error))
			{
				if (entry.is_regular_file() && entry.path().extension() == ".cmdl") names.push_back(entry.path().filename().replace_extension("").string());
			}
		}
		std::sort(names.begin(), names.end());
		std::ostringstream json;
		json << '[';
		for (std::size_t index = 0; index < names.size(); ++index)
		{
			if (index > 0) json << ',';
			json << '"' << jsonEscape(names[index]) << '"';
		}
		json << ']';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/levels")
	{
		std::vector<std::string> files;
		std::error_code error;
		if (std::filesystem::is_directory(levelsPath, error)) {
			for (const auto& entry : std::filesystem::directory_iterator(levelsPath, error))
				if (entry.is_regular_file() && entry.path().extension() == ".lvl") files.push_back(entry.path().filename().string());
		}
		std::sort(files.begin(), files.end());
		std::ostringstream json;
		json << '[';
		for (std::size_t index = 0; index < files.size(); ++index) {
			if (index) json << ',';
			json << '"' << jsonEscape(files[index]) << '"';
		}
		json << ']';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/model-documents")
	{
		struct ModelDocument { std::string file; std::string name; std::string id; };
		std::vector<ModelDocument> files;
		std::error_code error;
		if (std::filesystem::is_directory(modelsPath, error)) {
			for (const auto& entry : std::filesystem::directory_iterator(modelsPath, error)) {
				if (!entry.is_regular_file() || entry.path().extension() != ".cmdl") continue;
				std::ifstream input(entry.path());
				std::string line, name, id;
				while (std::getline(input, line)) {
					if (!line.empty() && line.back() == '\r') line.pop_back();
					if (line.rfind("model_name,", 0) == 0) name = line.substr(11);
					else if (line.rfind("metadata,", 0) == 0) id = line.substr(9);
				}
				files.push_back({entry.path().filename().string(), name.empty() ? entry.path().stem().string() : name, id});
			}
		}
		std::sort(files.begin(), files.end(), [](const auto& first, const auto& second) { return first.name == second.name ? first.file < second.file : first.name < second.name; });
		std::ostringstream json;
		json << '[';
		for (std::size_t index = 0; index < files.size(); ++index) {
			if (index) json << ',';
			json << "{\"file\":\"" << jsonEscape(files[index].file) << "\",\"name\":\"" << jsonEscape(files[index].name) << "\",\"id\":\"" << jsonEscape(files[index].id) << "\"}";
		}
		json << ']';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/presets")
	{
		std::vector<std::string> names;
		std::filesystem::path presetFile = std::filesystem::path(assetsPath) / "presets" / "lighting.txt";
		std::ifstream input(presetFile);
		std::string line;
		while (std::getline(input, line))
		{
			std::istringstream row(line);
			std::string type, name;
			if (std::getline(row, type, ',') && std::getline(row, name, ',') &&
				(type == "directional" || type == "point" || type == "spot")) names.push_back(name);
		}
		std::sort(names.begin(), names.end());
		std::ostringstream json;
		json << '[';
		for (std::size_t index = 0; index < names.size(); ++index)
		{
			if (index > 0) json << ',';
			json << '"' << jsonEscape(names[index]) << '"';
		}
		json << ']';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path.rfind("/api/console", 0) == 0)
	{
		// Optional ?after=N returns only lines newer than N.
		std::size_t after = 0;
		std::size_t marker = path.find("after=");
		if (marker != std::string::npos) after = static_cast<std::size_t>(std::strtoull(path.c_str() + marker + 6, nullptr, 10));
		auto lines = getConsoleLines(after);
		std::ostringstream json;
		json << "{\"next\":" << lines.second << ",\"lines\":[";
		for (std::size_t index = 0; index < lines.first.size(); ++index) {
			if (index) json << ',';
			json << '"' << jsonEscape(lines.first[index]) << '"';
		}
		json << "]}";
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/wheel-state")
	{
		std::lock_guard<std::mutex> lock(selectionsMutex);
		std::ostringstream json;
		json << "{\"mode\":\"" << jsonEscape(wheelState.mode)
			<< "\",\"workspace\":\"" << jsonEscape(wheelState.workspace)
			<< "\",\"documentName\":\"" << jsonEscape(wheelState.documentName)
			<< "\",\"documentPath\":\"" << jsonEscape(wheelState.documentPath)
			<< "\",\"mouseCaptured\":" << (wheelState.mouseCaptured ? "true" : "false")
			<< ",\"focusedCompoundModelId\":\"" << wheelState.focusedCompoundModelId << '"'
			<< ",\"focusedShapeId\":\"" << wheelState.focusedShapeId << '"'
			<< ",\"targetKind\":\"" << jsonEscape(wheelState.targetKind)
			<< "\",\"targetId\":\"" << wheelState.targetId
			<< "\",\"targetToken\":\"" << wheelState.targetToken
			<< "\",\"gridPrecision\":\"" << jsonEscape(wheelState.gridPrecision)
			<< "\",\"actionRequestId\":\"" << wheelState.actionRequestId
			<< "\",\"actionSucceeded\":" << (wheelState.actionSucceeded ? "true" : "false")
			<< ",\"actionMessage\":\"" << jsonEscape(wheelState.actionMessage)
			<< "\",\"shape\":\"" << jsonEscape(wheelState.shape)
			<< "\",\"solid\":" << (wheelState.solid ? "true" : "false")
			<< ",\"textures\":[";
		for (std::size_t index = 0; index < wheelState.textures.size(); ++index) {
			if (index) json << ',';
			json << '"' << jsonEscape(wheelState.textures[index]) << '"';
		}
		json << ']'
			<< ",\"shapeOption\":" << wheelState.shapeOption
			<< ",\"compoundOption\":" << wheelState.compoundOption
			<< ",\"width\":" << jsonFloat(wheelState.width)
			<< ",\"height\":" << jsonFloat(wheelState.height)
			<< ",\"depth\":" << jsonFloat(wheelState.depth)
			<< ",\"scale\":" << jsonFloat(wheelState.scale)
			<< ",\"rotationX\":" << jsonFloat(wheelState.rotationX)
			<< ",\"rotationY\":" << jsonFloat(wheelState.rotationY)
			<< ",\"rotationZ\":" << jsonFloat(wheelState.rotationZ)
			<< ",\"shapeRotationX\":" << jsonFloat(wheelState.shapeRotationX)
			<< ",\"shapeRotationY\":" << jsonFloat(wheelState.shapeRotationY)
			<< ",\"shapeRotationZ\":" << jsonFloat(wheelState.shapeRotationZ) << '}';
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "GET" && path == "/api/selections")
	{
		std::lock_guard<std::mutex> lock(selectionsMutex);
		std::ostringstream json;
		json << '{'
			<< "\"side\":\"" << jsonEscape(sideSelection)
			<< "\",\"front\":\"" << jsonEscape(frontSelection)
			<< "\",\"back\":\"" << jsonEscape(backSelection)
			<< "\",\"top\":\"" << jsonEscape(controls.top)
			<< "\",\"bottom\":\"" << jsonEscape(controls.bottom)
			<< "\",\"left\":\"" << jsonEscape(controls.left)
			<< "\",\"right\":\"" << jsonEscape(controls.right)
			<< "\",\"shaft\":\"" << jsonEscape(controls.shaft)
			<< "\",\"placementMode\":\"" << jsonEscape(controls.placementMode)
			<< "\",\"gridPrecision\":\"" << jsonEscape(controls.gridPrecision)
			<< "\",\"reposition\":" << (controls.reposition ? "true" : "false")
			<< ",\"shape\":\"" << jsonEscape(controls.shape)
			<< "\",\"width\":" << controls.width
			<< ",\"height\":" << controls.height
			<< ",\"depth\":" << controls.depth
			<< ",\"rotationX\":" << controls.rotationX
			<< ",\"rotationY\":" << controls.rotationY
			<< ",\"rotationZ\":" << controls.rotationZ
			<< ",\"cubemap\":\"" << jsonEscape(controls.cubemap)
			<< "\",\"solid\":" << (controls.solid ? "true" : "false")
			<< ",\"collationHeight\":" << controls.collationHeight
			<< ",\"collationWidth\":" << controls.collationWidth
			<< ",\"collationDepth\":" << controls.collationDepth
			<< ",\"compoundModel\":\"" << jsonEscape(controls.compoundModel)
			<< "\",\"compoundScale\":" << controls.compoundScale
			<< ",\"compoundRotationX\":" << controls.compoundRotationX
			<< ",\"compoundRotationY\":" << controls.compoundRotationY
			<< ",\"compoundRotationZ\":" << controls.compoundRotationZ
			<< ",\"lightType\":\"" << jsonEscape(controls.lightType)
			<< "\",\"presetLight\":\"" << jsonEscape(controls.presetLight)
			<< "\"}";
		sendResponse(clientSocket, 200, "OK", "application/json", json.str());
	}
	else if (method == "POST" && path == "/api/selections")
	{
		std::string side = extractJsonString(body, "side");
		std::string front = extractJsonString(body, "front");
		std::string back = extractJsonString(body, "back");
		std::string action = extractJsonString(body, "action");
		std::string changed = extractJsonString(body, "changed");
		{
			std::lock_guard<std::mutex> lock(selectionsMutex);
			uint64_t targetId = extractJsonUint64(body, "targetId");
			if (controlsReceived && controls.targetId != targetId) controls.changed.clear();
			controls.targetId = targetId;
			if (findJsonValue(body, "changed") == std::string::npos) controls.changed.insert("*");
			else
			{
				std::istringstream changes(changed);
				std::string field;
				while (std::getline(changes, field, ',')) if (!field.empty()) controls.changed.insert(field);
			}
			controls.shapeWheelOption = extractJsonUnsigned(body, "shapeWheelOption", controls.shapeWheelOption);
			controls.compoundWheelOption = extractJsonUnsigned(body, "compoundWheelOption", controls.compoundWheelOption);
			sideSelection = side;
			frontSelection = front;
			backSelection = back;
			controls.placementMode = extractJsonString(body, "placementMode");
			controls.gridPrecision = extractJsonString(body, "gridPrecision");
			controls.reposition = extractJsonBool(body, "reposition", controls.reposition);
			controls.shape = extractJsonString(body, "shape");
			controls.width = extractJsonFloat(body, "width", controls.width);
			controls.height = extractJsonFloat(body, "height", controls.height);
			controls.depth = extractJsonFloat(body, "depth", controls.depth);
			controls.rotationX = extractJsonFloat(body, "rotationX", controls.rotationX);
			controls.rotationY = extractJsonFloat(body, "rotationY", controls.rotationY);
			controls.rotationZ = extractJsonFloat(body, "rotationZ", controls.rotationZ);
			controls.side = side;
			controls.front = front;
			controls.back = back;
			controls.top = extractJsonString(body, "top");
			controls.bottom = extractJsonString(body, "bottom");
			controls.left = extractJsonString(body, "left");
			controls.right = extractJsonString(body, "right");
			controls.shaft = extractJsonString(body, "shaft");
			controls.cubemap = extractJsonString(body, "cubemap");
			controls.solid = extractJsonBool(body, "solid", controls.solid);
			controls.collationHeight = extractJsonUnsigned(body, "collationHeight", controls.collationHeight);
			controls.collationWidth = extractJsonUnsigned(body, "collationWidth", controls.collationWidth);					controls.collationDepth = extractJsonUnsigned(body, "collationDepth", controls.collationDepth);			controls.compoundModel = extractJsonString(body, "compoundModel");
			controls.compoundScale = extractJsonFloat(body, "compoundScale", controls.compoundScale);
			controls.compoundRotationX = extractJsonFloat(body, "compoundRotationX", controls.compoundRotationX);
			controls.compoundRotationY = extractJsonFloat(body, "compoundRotationY", controls.compoundRotationY);
			controls.compoundRotationZ = extractJsonFloat(body, "compoundRotationZ", controls.compoundRotationZ);
			controls.lightType = extractJsonString(body, "lightType");
			controls.presetLight = extractJsonString(body, "presetLight");
			controlsReceived = true;
			if (!action.empty()) pendingActions.push_back({action, extractJsonString(body, "value"), extractJsonUint64(body, "requestId")});
		}
		sendResponse(clientSocket, 200, "OK", "application/json", "{\"ok\":true}");
	}
	else if (method == "GET" && path.rfind("/assets/textures/", 0) == 0)
	{
		std::string filename = urlDecode(path.substr(17));
		std::filesystem::path texturePath = std::filesystem::path(assetsPath) / "textures" / filename;
		std::string content = readFile(texturePath);
		if (content.empty()) sendResponse(clientSocket, 404, "Not Found", "text/plain", "Texture not found");
		else sendResponse(clientSocket, 200, "OK", mimeType(texturePath), content);
	}
	else
	{
		sendResponse(clientSocket, 404, "Not Found", "text/plain", "Not found");
	}

	close(clientSocket);
}
