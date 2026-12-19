#pragma once

#include <atomic>
#include <array>
#include <mutex>
#include <deque>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include <streambuf>
#include <iostream>

// Tees std::cout into the editor web server's console ring buffer.
// Uses a dedicated mutex so it never re-locks the server's selections mutex.
class EditorConsoleBuffer : public std::streambuf
{
public:
	EditorConsoleBuffer(std::streambuf* original, std::deque<std::string>& lines, std::mutex& mutex, std::size_t& dropped, std::size_t capacity)
		: original(original), lines(lines), mutex(mutex), dropped(dropped), capacity(capacity) {}

protected:
	int_type overflow(int_type character) override
	{
		if (traits_type::eq_int_type(character, traits_type::eof())) return traits_type::not_eof(character);
		char value = traits_type::to_char_type(character);
		append(value);
		return original ? original->sputc(character) : character;
	}

	std::streamsize xsputn(const char* data, std::streamsize count) override
	{
		for (std::streamsize index = 0; index < count; ++index) append(data[index]);
		return original ? original->sputn(data, count) : count;
	}

private:
	void evict()
	{
		while (lines.size() > capacity) { lines.pop_front(); ++dropped; }
	}

	void append(char value)
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (value == '\n')
		{
			lines.push_back(pending);
			pending.clear();
			evict();
		}
		else
		{
			pending += value;
			// Keep pathological single lines from growing without bound.
			if (pending.size() > 4096)
			{
				lines.push_back(pending);
				pending.clear();
				evict();
			}
		}
	}

	std::streambuf* original;
	std::deque<std::string>& lines;
	std::mutex& mutex;
	std::size_t& dropped;
	std::size_t capacity;
	std::string pending;
};

struct EditorControls
{
	std::set<std::string> changed;
	uint64_t targetId = 0;
	unsigned int shapeWheelOption = 0;
	unsigned int compoundWheelOption = 0;
	std::string placementMode;
	std::string gridPrecision;
	bool reposition = false;
	std::string shape;
	float width = 0.0f;
	float height = 0.0f;
	float depth = 0.0f;
	float rotationX = 0.0f;
	float rotationY = 0.0f;
	float rotationZ = 0.0f;
	std::string side;
	std::string front;
	std::string back;
	std::string top;
	std::string bottom;
	std::string left;
	std::string right;
	std::string shaft;
	std::string cubemap;
	bool solid = true;
	unsigned int collationHeight = 1;
	unsigned int collationWidth = 1;
	unsigned int collationDepth = 1;
	std::string compoundModel;
	float compoundScale = 1.0f;
	float compoundRotationX = 0.0f;
	float compoundRotationY = 0.0f;
	float compoundRotationZ = 0.0f;
	std::string lightType;
	std::string presetLight;
};

struct EditorAction
{
	std::string name;
	std::string value;
	uint64_t requestId = 0;
};

struct EditorWheelState
{
	std::string mode;
	bool mouseCaptured = true;
	std::string targetKind;
	uint64_t focusedCompoundModelId = 0;
	uint64_t focusedShapeId = 0;
	std::string workspace = "level";
	std::string documentName;
	std::string documentPath;
	uint64_t targetId = 0;
	uint64_t targetToken = 0;
	std::string gridPrecision;
	uint64_t actionRequestId = 0;
	bool actionSucceeded = false;
	std::string actionMessage;
	std::string shape;
	bool solid = true;
	std::array<std::string, 7> textures;
	unsigned int shapeOption = 0;
	unsigned int compoundOption = 0;
	float width = 0.1f;
	float height = 0.1f;
	float depth = 0.1f;
	float scale = 1.0f;
	float rotationX = 0.0f;
	float rotationY = 0.0f;
	float rotationZ = 0.0f;
	float shapeRotationX = 0.0f;
	float shapeRotationY = 0.0f;
	float shapeRotationZ = 0.0f;
};

class EditorWebServer {
public:
	EditorWebServer(unsigned short port, std::string assetsPath, std::string levelsPath = "levels", std::string modelsPath = "");
	~EditorWebServer();

	bool start();
	unsigned short getPort() const;
	void stop();
	bool getSelections(std::string& side, std::string& front, std::string& back) const;
	bool getControls(EditorControls& controls);
	bool consumeAction(EditorAction& action);
	void setWheelState(const EditorWheelState& state);
	EditorWheelState getWheelState() const;
	// Redirects std::cout into a ring buffer retrievable via /api/console.
	void captureConsole(std::size_t capacity = 500);
	// Returns lines after the given index (0 = from the start) and the next index.
	std::pair<std::vector<std::string>, std::size_t> getConsoleLines(std::size_t after) const;

private:
	void serveLoop();
	void handleClient(int clientSocket);

	unsigned short port;
	std::string assetsPath;
	std::string levelsPath;
	std::string modelsPath;
	int listenSocket = -1;
	std::atomic<bool> running{false};
	std::thread serverThread;
	mutable std::mutex selectionsMutex;
	std::string sideSelection;
	std::string frontSelection;
	std::string backSelection;
	EditorControls controls;
	EditorWheelState wheelState;
	bool controlsReceived = false;
	std::deque<std::string> consoleLines;
	std::string consolePending;
	EditorConsoleBuffer* consoleBuffer = nullptr;
	std::streambuf* originalCoutBuffer = nullptr;
	mutable std::mutex consoleMutex;
	std::size_t consoleCapacity = 500;
	std::size_t droppedLines = 0; // lines evicted from the front of the ring buffer
	std::deque<EditorAction> pendingActions;
};
