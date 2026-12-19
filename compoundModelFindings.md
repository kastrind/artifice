# Compound Model Findings

The three findings below have been addressed. Automated regression tests cover their underlying behavior; interactive editor workflows still require manual verification.

## Repeated Placement: Light IDs

[Engine3DEdModel.cpp](Engine3DEdModel.cpp) copies light IDs from the compound asset and uses them for the new handles. Placing the same asset twice therefore creates lights with matching IDs. During preview, the first light with a matching ID is updated; deletion also removes the first matching light. The user's test confirmed that the remaining model's lights were present after deleting one instance and reloading the level, but it does not establish which light was updated or removed before the reload.

Fix: [CompoundModel.cpp](CompoundModel.cpp) assigns matching runtime IDs to each instance's lights and handles during editor placement and level loading. The asset's saved IDs are unchanged.

## Placement: Root Rotation

In [Engine3DEdModel.cpp](Engine3DEdModel.cpp), the preview loop includes the root after setting its model matrix. The root's rotation is multiplied into that matrix a second time, so the root can appear rotated differently from its children when placement rotation is nonzero. Its scale is not multiplied twice by this loop; the earlier review's claim that it was is incorrect.

Fix: Placement updates the root transform once, then transforms only the child parts.

## Nesting: Child Asset Identity

[Level.cpp](Level.cpp) recursively loads a nested compound model and appends its parts to the parent's models. Afterwards, [CompoundModel.cpp](CompoundModel.cpp) assigns the parent's `compoundModelId` and `headModel` to all subsequent parts, including nested heads. For example, [1771665163706.cmdl](assets/compoundModels/1771665163706.cmdl) references child `1769561498152`, but the parent load overwrites that child's ID in memory. Saving or editing the hierarchy may consequently flatten it or write the wrong child reference.

Fix: Loaded parts retain their compound ancestry, including shared heads, so saving writes the appropriate nested reference. Child-owned lights remain associated with the child and are not serialized again in the parent.