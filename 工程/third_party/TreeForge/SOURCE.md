# TreeForge

The offline compiler uses the recursive growth generator and its willow preset. The original Python import dependencies, the preset and MIT license are included here without modification. The UI, exporter, other presets, samples and generated data are omitted. The generator does not run inside the game.

- [TreeForge](https://github.com/Kapilthakur1520/treeforge/tree/61d3d49676423265ec8df3c8492ef42c01d0a22c)
- [Recursive growth](https://github.com/Kapilthakur1520/treeforge/blob/61d3d49676423265ec8df3c8492ef42c01d0a22c/treeforge/generators/recursive.py)
- [Willow preset](https://github.com/Kapilthakur1520/treeforge/blob/61d3d49676423265ec8df3c8492ef42c01d0a22c/treeforge/presets/builtin/willow.json)

For this project, `tools/willow.py` selects eight seeds, adapts the growth parameters and normalizes the branch coordinates. `src/salix.inl` fits the tree at each bank, constructs the branches and attaches the corresponding seasonal willow foliage from 3D FreeGameUI.

