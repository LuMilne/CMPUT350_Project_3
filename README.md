# CMPUT 350 HW 3

## Participants:
 - Lucas Milne: (LuMilne, lemilne, 1646921)
 - Cooper Sobey: (CooperSobey, csobey, 1864399)

## AI Disclosure
12/07/2026
 - AI used to speed up refactoring process in order to have functional shader performance before Dec 7 11:59pm
 - Prompt: "Add a ShaderManager object to ECSEngine and refactor SpriteComponent to hold the name of a shader instead of the shader itself. Do not make unnecessary edits to ShaderManager unless absolutely necessary for basic function"
 - Outcome: 
   - Additional constructor created for registering Shaders with paths to both vertex and fragment shader.
   - ShaderManager obj + getter added to ECSEngine (this edit predates merging Scene implementation. Will correct later)
   - Getter function added in SpriteSystem.h
   - Conditional draw using existing shader in SpriteSystem.h (if component.shaderName != nullptr). Otherwise renders as in Project 2.
   - SpriteComponent edited to contain a key used for Shader reference in ShaderManager rather than direct object access.
 - Review: Edits were verified before committing to usage. Implementing shader usage in components implemented afterwards

12/08/2026
 - AI used to resolve issue with calling scene creation functions within ECSEngine after some difficulty.
 - Prompt: "How to allow ECSEngine to call makePauseScene"
 - Outcome:
   - Callback functions from ECSEngine.h to main.cpp via implementing SceneFactory and corresponding setters. 
 - Review: Suggested solution was implemented directly after performance was verified. Future use for victory/failure scene calls considered