// extract_w3x.cpp — распаковка файлов данных из карты Warcraft III (.w3x)
// Сборка:
//   g++ -std=c++11 -I/tmp/StormLib/src scripts/extract_w3x.cpp /tmp/storm-build/libstorm.a -lz -lbz2 -o /tmp/extract_w3x
// Запуск:
//   /tmp/extract_w3x <map.w3x> <outdir> [file ...]
// Без списка файлов — печатает содержимое архива. С именами — извлекает их.
#include <StormLib.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
    if (argc < 3) { printf("usage: %s <map.w3x> <outdir> [file ...]\n", argv[0]); return 2; }

    HANDLE h = NULL;
    if (!SFileOpenArchive(argv[1], 0, STREAM_FLAG_READ_ONLY, &h))
    {
        printf("SFileOpenArchive failed, error=%u\n", (unsigned)SErrGetLastError());
        return 1;
    }

    // Список всех файлов архива
    SFILE_FIND_DATA fd;
    memset(&fd, 0, sizeof(fd));
    HANDLE find = SFileFindFirstFile(h, "*", &fd, NULL);
    std::vector<std::string> all;
    if (find != NULL)
    {
        do
        {
            all.push_back(std::string(fd.cFileName));
            printf("FILE: %-24s %10u b\n", fd.cFileName, (unsigned)fd.dwFileSize);
        } while (SFileFindNextFile(find, &fd));
        SFileFindClose(find);
    }
    else
    {
        printf("(find failed, error=%u)\n", (unsigned)SErrGetLastError());
    }

    // Запрошенные файлы открываем ПО ИМЕНИ напрямую (защищённые карты
    // прячут имена из listfile, но хэш-записи остаются)
    std::vector<std::string> wanted;
    for (int i = 3; i < argc; ++i) wanted.push_back(argv[i]);

    if (wanted.empty())
    {
        for (std::size_t i = 0; i < all.size(); ++i)
            wanted.push_back(all[i]);
    }

    for (std::size_t i = 0; i < wanted.size(); ++i)
    {
        const std::string& name = wanted[i];

        HANDLE fh = NULL;
        if (!SFileOpenFileEx(h, name.c_str(), 0, &fh))
        {
            printf("open %s failed (%u)\n", name.c_str(), (unsigned)SErrGetLastError());
            continue;
        }
        DWORD size = SFileGetFileSize(fh, NULL);
        std::vector<char> buf(size);
        DWORD read = 0;
        if (!SFileReadFile(fh, &buf[0], size, &read, NULL))
        {
            printf("read %s failed (%u)\n", name.c_str(), (unsigned)SErrGetLastError());
            SFileCloseFile(fh);
            continue;
        }
        SFileCloseFile(fh);

        std::string out(argv[2]);
        if (!out.empty() && out[out.size() - 1] != '/') out += '/';
        // вложенные пути (Scripts\\war3map.j) — выпрямляем
        std::string flat;
        for (std::size_t c = 0; c < name.size(); ++c)
            flat += (name[c] == '\\') ? '_' : name[c];
        out += flat;

        FILE* f = fopen(out.c_str(), "wb");
        if (f) { fwrite(&buf[0], 1, read, f); fclose(f); printf("EXTRACTED %s (%u b)\n", out.c_str(), read); }
        else  printf("write %s failed\n", out.c_str());
    }

    SFileCloseArchive(h);
    return 0;
}
