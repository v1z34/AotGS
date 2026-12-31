#define _CRT_SECURE_NO_WARNINGS

#include "ResourceManager.h"
#include <windows.h>
#include <iostream>
#include <algorithm>
#include <cctype>

namespace
{
    void ToLowerInPlace(std::string& s)
    {
        for (std::size_t i = 0; i < s.size(); ++i)
            s[i] = (char)std::tolower((unsigned char)s[i]);
    }

    std::string GetExtension(const std::string& path)
    {
        std::size_t dot = path.find_last_of('.');
        if (dot == std::string::npos) return "";
        std::string ext = path.substr(dot + 1);
        ToLowerInPlace(ext);
        return ext;
    }

    std::string GetNameWithoutExt(const std::string& name)
    {
        std::size_t dot = name.find_last_of('.');
        if (dot == std::string::npos) return name;
        return name.substr(0, dot);
    }
}

ResourceManager::ResourceManager(const std::string& root)
    : root_(root)
{
    while (!root_.empty() &&
           (root_[root_.size() - 1] == '/' || root_[root_.size() - 1] == '\\'))
    {
        root_.erase(root_.size() - 1);
    }
}

bool ResourceManager::LoadAll()
{
    if (GetFileAttributesA(root_.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        std::cerr << "ResourceManager: папка не найдена: " << root_ << "\n";
        return false;
    }

    ScanDirectory(root_, "");

    std::cout << "ResourceManager: "
              << "textures=" << textures_.size()
              << " fonts=" << fonts_.size()
              << " sounds=" << soundBuffers_.size()
              << " music=" << music_.size()
              << " shaders=" << shaders_.size()
              << "\n";
    return true;
}

void ResourceManager::ScanDirectory(const std::string& dir, const std::string& prefix)
{
    std::string mask = dir + "\\*";
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(mask.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    do
    {
        std::string name = fd.cFileName;
        if (name == "." || name == "..") continue;

        std::string fullPath = dir + "\\" + name;
        std::string key = prefix.empty() ? name : (prefix + "/" + name);

        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            ScanDirectory(fullPath, key);
        }
        else
        {
            std::string ext = GetExtension(name);

            if (ext == "png" || ext == "jpg" || ext == "jpeg" ||
                ext == "bmp" || ext == "tga" || ext == "gif" ||
                ext == "ttf" || ext == "otf" ||
                ext == "wav" || ext == "ogg" || ext == "flac" ||
                ext == "vert" || ext == "frag")
            {
                std::string fileNoExt = GetNameWithoutExt(name);
                std::string keyNoExt = prefix.empty()
                    ? fileNoExt
                    : (prefix + "/" + fileNoExt);

                LoadFile(fullPath, keyNoExt);
            }
        }
    } while (FindNextFileA(h, &fd));

    FindClose(h);
}

void ResourceManager::LoadFile(const std::string& fullPath, const std::string& keyNoExt)
{
    std::string ext = GetExtension(fullPath);

    if (ext == "png" || ext == "jpg" || ext == "jpeg" ||
        ext == "bmp" || ext == "tga" || ext == "gif")
    {
        std::unique_ptr<sf::Texture> tex(new sf::Texture());
        if (tex->loadFromFile(fullPath))
        {
            tex->setSmooth(true);
            textures_[keyNoExt] = std::move(tex);
        }
        else
        {
            std::cerr << "ResourceManager: не загружена текстура: " << fullPath << "\n";
        }
    }
    else if (ext == "ttf" || ext == "otf")
    {
        std::unique_ptr<sf::Font> font(new sf::Font());
        if (font->loadFromFile(fullPath))
            fonts_[keyNoExt] = std::move(font);
        else
            std::cerr << "ResourceManager: не загружен шрифт: " << fullPath << "\n";
    }
    else if (ext == "wav")
    {
        std::unique_ptr<sf::SoundBuffer> buf(new sf::SoundBuffer());
        if (buf->loadFromFile(fullPath))
            soundBuffers_[keyNoExt] = std::move(buf);
        else
            std::cerr << "ResourceManager: не загружен звук: " << fullPath << "\n";
    }
    else if (ext == "ogg" || ext == "flac")
    {
        std::unique_ptr<sf::Music> m(new sf::Music());
        if (m->openFromFile(fullPath))
            music_[keyNoExt] = std::move(m);
        else
            std::cerr << "ResourceManager: не загружена музыка: " << fullPath << "\n";
    }
    else if (ext == "vert" || ext == "frag")
    {
        std::unique_ptr<sf::Shader> sh(new sf::Shader());
        sf::Shader::Type type = (ext == "vert")
            ? sf::Shader::Vertex
            : sf::Shader::Fragment;

        if (sh->loadFromFile(fullPath, type))
            shaders_[keyNoExt] = std::move(sh);
        else
            std::cerr << "ResourceManager: не загружен шейдер: " << fullPath << "\n";
    }
}

sf::Texture* ResourceManager::Texture(const std::string& name)
{
    std::map<std::string, std::unique_ptr<sf::Texture> >::iterator it = textures_.find(name);
    return (it == textures_.end()) ? 0 : it->second.get();
}

sf::Font* ResourceManager::Font(const std::string& name)
{
    std::map<std::string, std::unique_ptr<sf::Font> >::iterator it = fonts_.find(name);
    return (it == fonts_.end()) ? 0 : it->second.get();
}

sf::SoundBuffer* ResourceManager::SoundBuffer(const std::string& name)
{
    std::map<std::string, std::unique_ptr<sf::SoundBuffer> >::iterator it = soundBuffers_.find(name);
    return (it == soundBuffers_.end()) ? 0 : it->second.get();
}

sf::Music* ResourceManager::Music(const std::string& name)
{
    std::map<std::string, std::unique_ptr<sf::Music> >::iterator it = music_.find(name);
    return (it == music_.end()) ? 0 : it->second.get();
}

sf::Shader* ResourceManager::Shader(const std::string& name)
{
    std::map<std::string, std::unique_ptr<sf::Shader> >::iterator it = shaders_.find(name);
    return (it == shaders_.end()) ? 0 : it->second.get();
}

void ResourceManager::PlaySound(const std::string& name, float volume)
{
    sf::SoundBuffer* buf = SoundBuffer(name);
    if (buf == 0) return;

    // Убираем уже отыгравшие звуки
    for (std::size_t i = 0; i < activeSounds_.size(); )
    {
        if (activeSounds_[i]->getStatus() == sf::Sound::Stopped)
            activeSounds_.erase(activeSounds_.begin() + i);
        else
            ++i;
    }

    std::unique_ptr<sf::Sound> snd(new sf::Sound());
    snd->setBuffer(*buf);
    snd->setVolume(volume);
    snd->play();
    activeSounds_.push_back(std::move(snd));
}

namespace oh
{
    ResourceManager& Res()
    {
        static ResourceManager rm("Resources");
        static bool loaded = false;
        if (!loaded)
        {
            rm.LoadAll();
            loaded = true;
        }
        return rm;
    }
}