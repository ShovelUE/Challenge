# Project Instructions

## C++ Coding Standards

- write .md files into a subfolder ./Docs/
- never remove ToDo comments unless fully implemented
- write private functions at the end of the file after public functions
- write modern `C++23` code according to latest standard


## Unreal Engine
- use the MCP server at `./.mcp.json` to control UE
- verify your changes by taking screenshots of the viewport in PIE and compare with the desired output
- make player actions public in C++ and use BlueprintCallable UFUNCTION (so Python plugin auto-exposes)
- after calling UE `Build.sh` to compile project files (the `.uproject`) an Editor restart is required
- don't start Ureal Engine using a background script that owns the process. Ensure the background script can exit without killing UE.


## Workflow
- don't use `git commit` and `git add` unless explicitly instructed
- when done implementing any task that requires human verification: enter PIE at the corresponding location


## Testing
