#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>
#include <map>
#include <memory>
#include <vector>

class ResourceManager
{
public:
    explicit ResourceManager(const std::string& root = "Resources");

    bool LoadAll();

    sf::Texture*     Texture(const std::string& name);
    sf::Font*        Font(const std::string& name);
    sf::SoundBuffer* SoundBuffer(const std::string& name);
    sf::Music*       Music(const std::string& name);
    sf::Shader*      Shader(const std::string& name);

    void PlaySound(const std::string& name, float volume = 100.f);

    const std::string& Root() const { return root_; }

private:
    void ScanDirectory(const std::string& dir, const std::string& prefix);
    void LoadFile(const std::string& fullPath, const std::string& keyNoExt);

    std::string root_;

    std::map<std::string, std::unique_ptr<sf::Texture> >     textures_;
    std::map<std::string, std::unique_ptr<sf::Font> >        fonts_;
    std::map<std::string, std::unique_ptr<sf::SoundBuffer> > soundBuffers_;
    std::map<std::string, std::unique_ptr<sf::Music> >       music_;
    std::map<std::string, std::unique_ptr<sf::Shader> >      shaders_;

    std::vector<std::unique_ptr<sf::Sound> > activeSounds_;
};

namespace oh
{
    ResourceManager& Res();
}

// Макросы для удобства (ключ — путь внутри Resources без расширения)
#define RES_TEXTURE(name) (oh::Res().Texture(name))
#define RES_FONT(name)    (oh::Res().Font(name))
#define RES_SOUND(name)   (oh::Res().SoundBuffer(name))
#define RES_MUSIC(name)   (oh::Res().Music(name))
#define RES_SHADER(name)  (oh::Res().Shader(name))

// Короткие алиасы
#define TEXTURE(name) RES_TEXTURE(name)
#define FONT(name)    RES_FONT(name)
#define SOUND(name)   RES_SOUND(name)
#define MUSIC(name)   RES_MUSIC(name)
#define SHADER(name)  RES_SHADER(name)