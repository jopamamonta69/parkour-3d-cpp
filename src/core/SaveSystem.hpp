#pragma once
#include <fstream>
#include <string>

struct SaveData {
    int bestScore = 0;
    float mouseSensitivity = 0.0025f;
    float fov = 80.0f;
    int language = 0; // 0 = EN, 1 = RU
    int msaa = 1;     // 1 = ON (MSAA 4x), 0 = OFF
    int vsync = 1;    // 1 = ON, 0 = OFF
};

class SaveSystem {
public:
    static void Save(const SaveData& data, const std::string& filename = "save.cfg") {
        std::ofstream out(filename);
        if (!out.is_open()) return;

        out << "bestScore " << data.bestScore << "\n";
        out << "mouseSensitivity " << data.mouseSensitivity << "\n";
        out << "fov " << data.fov << "\n";
        out << "language " << data.language << "\n";
        out << "msaa " << data.msaa << "\n";
        out << "vsync " << data.vsync << "\n";
    }

    static SaveData Load(const std::string& filename = "save.cfg") {
        SaveData data;
        std::ifstream in(filename);
        if (!in.is_open()) return data;

        std::string key;
        while (in >> key) {
            if (key == "bestScore") in >> data.bestScore;
            else if (key == "mouseSensitivity") in >> data.mouseSensitivity;
            else if (key == "fov") in >> data.fov;
            else if (key == "language") in >> data.language;
            else if (key == "msaa") in >> data.msaa;
            else if (key == "vsync") in >> data.vsync;
        }
        return data;
    }
};