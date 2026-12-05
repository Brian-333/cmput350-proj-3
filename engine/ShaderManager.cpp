#include "ShaderManager.h"

#include <iostream>

namespace ECSEngine {

// Written with help of Cursor.
// Prompt: Create the template files from the project spec for the changes
/**
 * Load a fragment shader from a file and store it under a name.
 * Registering an existing name reloads that shader in place, so pointers to it stay valid.
 * @param shaderPath The path to the GLSL fragment shader file.
 * @param shaderName The name used to look up the shader.
 */
void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    if (!sf::Shader::isAvailable()) {
        std::cout << "Shaders are not available, skipping " << shaderName << "\n";
        return;
    }
    auto [it, inserted] = mShaders.try_emplace(shaderName);
    if (!it->second.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        std::cout << "Error loading shader " << shaderPath << "\n";
        if (inserted) mShaders.erase(it);
    }
}

/**
 * Get a shader by name.
 * @param shaderName The name the shader was registered under.
 * @return The shader, or nullptr if no shader was registered under that name. The pointer stays
 * valid until the shader manager (and so its scene) is destroyed.
 */
sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    if (it == mShaders.end()) return nullptr;
    return &it->second;
}

}  // namespace ECSEngine
