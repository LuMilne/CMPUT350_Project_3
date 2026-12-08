#include <cassert>
#include <iostream>
#include <utility>


#include "ShaderManager.h"

namespace ECSEngine {
/**
 * @brief Creates and stores a vertex-only shader with a unique name in the shader manager
 * 
 * @param shaderPath the path to collect info for the shader
 * @param shaderName the key to search for the created shader
 * 
 * @note Logs an error if a call attempts to create a shader with a duplicate name
 * @note Logs an error if shaderPath fails to load a shader
 */
void ShaderManager::RegisterShader(const std::string &shaderPath, const std::string &shaderName) {
    if(mShaders.find(shaderName) != mShaders.end()) {   // ERROR: name not unique
        std::cerr << "ERROR[ShaderManager::RegisterShader]: Shader with name '" << shaderName << "' already exists.\n";
        return;
    }
    sf::Shader shader;
    if(!shader.loadFromFile(shaderPath, sf::Shader::Type::Vertex)) {    // ERROR: load failed
        std::cerr << "ERROR[ShaderManager::RegisterShader]: Could not load filepath '" << shaderPath << "' into shader.\n";
        return;
    }
    mShaders.emplace(shaderName, std::move(shader));
}

/**
 * @brief Creates and stores a vertex/fragment shader pair with a unique name.
 */
void ShaderManager::RegisterShader(const std::string &vertexShaderPath,
                                   const std::string &fragmentShaderPath,
                                   const std::string &shaderName) {
    if(mShaders.find(shaderName) != mShaders.end()) {
        std::cerr << "ERROR[ShaderManager::RegisterShader]: Shader with name '" << shaderName << "' already exists.\n";
        return;
    }

    sf::Shader shader;
    if(!shader.loadFromFile(vertexShaderPath, fragmentShaderPath)) {
        std::cerr << "ERROR[ShaderManager::RegisterShader]: Could not load shader files '"
                  << vertexShaderPath << "' and '" << fragmentShaderPath << "'.\n";
        return;
    }
    mShaders.emplace(shaderName, std::move(shader));
}

/**
 * @brief Retrieves a shader from the manager
 * 
 * @param shaderName the name of a shader stored in the manager
 * @returns a pointer to the corresponding shader in the manager, or nullptr if not found
 * 
 * @note Logs an error if a call returns a nullptr
 */
sf::Shader *ShaderManager::GetShader(const std::string &shaderName) {
    auto it = mShaders.find(shaderName);
    if(it == mShaders.end()) {  // ERROR: shader not found
        std::cerr << "ERROR[ShaderManager::GetShader]: Shader with name '" << shaderName << "' not found\n";
        return nullptr;
    }   
    return &it->second;
}
}  // namespace ECSEngine