#pragma once

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

/**
 * Loads and owns shaders, looked up by name. Each scene has its own shader manager.
 */
class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;
    void RegisterShader(const std::string& shaderPath, const std::string& shaderName);
    sf::Shader* GetShader(const std::string& shaderName);

private:
    std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine
