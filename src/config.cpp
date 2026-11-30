//
// Created by patri on 30.11.2026.
//

#include "config.h"
#include "exceptions.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <map>

namespace {

nlohmann::json readJsonFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw FileError("nu pot deschide fisierul de configurare " + path);
    }
    try {
        return nlohmann::json::parse(file);
    } catch (const nlohmann::json::parse_error& e) {
        throw DataError(path + " nu e un JSON valid (" + e.what() + ")");
    }
}

int readInt(const nlohmann::json& data, const std::string& key, int minValue) {
    if (!data.contains(key) || !data.at(key).is_number_integer()) {
        throw DataError("in config lipseste '" + key + "' sau nu e numar intreg");
    }
    const int value = data.at(key).get<int>();
    if (value < minValue) {
        throw DataError("'" + key + "' trebuie sa fie cel putin " + std::to_string(minValue));
    }
    return value;
}

double readFraction(const nlohmann::json& data, const std::string& key) {
    if (!data.contains(key) || !data.at(key).is_number()) {
        throw DataError("in config lipseste '" + key + "' sau nu e numar");
    }
    const double value = data.at(key).get<double>();
    if (value <= 0.0 || value > 1.0) {
        throw DataError("'" + key + "' trebuie sa fie intre 0 si 1");
    }
    return value;
}

bool readBool(const nlohmann::json& data, const std::string& key) {
    if (!data.contains(key) || !data.at(key).is_boolean()) {
        throw DataError("in config lipseste '" + key + "' sau nu e true/false");
    }
    return data.at(key).get<bool>();
}

std::string readText(const nlohmann::json& data, const std::string& key) {
    if (!data.contains(key) || !data.at(key).is_string() || data.at(key).get<std::string>().empty()) {
        throw DataError("in config lipseste '" + key + "' sau e gol");
    }
    return data.at(key).get<std::string>();
}

std::map<std::string, std::string> readMap(const nlohmann::json& data, const std::string& key) {
    if (!data.contains(key) || !data.at(key).is_object()) {
        throw DataError("in config lipseste '" + key + "' sau nu e obiect");
    }
    std::map<std::string, std::string> result;
    for (const auto& item : data.at(key).items()) {
        if (!item.value().is_string()) {
            throw DataError("'" + key + "' trebuie sa contina doar text, problema la " + item.key());
        }
        result[item.key()] = item.value().get<std::string>();
    }
    return result;
}

}

Config::Config(const std::string& path)
    : maxTypo(0), radius(0), maxPositions(0), stopWordThreshold(0.0), colors(false), barWidth(0),
      topTerms(0), sampleLength(0), demoWindow(0), demoDistance(0), phraseDistance(0), densityWindow(0) {
    const nlohmann::json data = readJsonFile(path);

    maxTypo = readInt(data, "typo", 0);
    radius = static_cast<std::size_t>(readInt(data, "raza", 0));
    maxPositions = static_cast<std::size_t>(readInt(data, "pozitii", 1));
    stopWordThreshold = readFraction(data, "pragStopWords");
    colors = readBool(data, "culori");
    barWidth = static_cast<std::size_t>(readInt(data, "latimeBara", 1));
    topTerms = static_cast<std::size_t>(readInt(data, "topTermeni", 1));
    sampleLength = static_cast<std::size_t>(readInt(data, "lungimeMostra", 1));
    demoWindow = readInt(data, "fereastraDemo", 1);
    demoDistance = readInt(data, "distantaDemo", 1);
    phraseDistance = readInt(data, "distantaFraza", 1);
    densityWindow = readInt(data, "fereastraDensitate", 1);
    documentExtension = readText(data, "extensieDocumente");
    equivalences = readMap(data, "echivalente");
}

void Config::set(const std::string& name, int value) {
    if (value < 0) {
        throw CommandError("valoarea pentru " + name + " nu poate fi negativa");
    }
    if (name == "typo") {
        maxTypo = value;
    } else if (name == "raza") {
        radius = static_cast<std::size_t>(value);
    } else if (name == "pozitii") {
        maxPositions = static_cast<std::size_t>(value);
    } else if (name == "culori") {
        colors = (value != 0);
    } else {
        throw CommandError("setare necunoscuta: " + name);
    }
}

int Config::getMaxTypo() const {
    return maxTypo;
}

std::size_t Config::getRadius() const {
    return radius;
}

std::size_t Config::getMaxPositions() const {
    return maxPositions;
}

double Config::getStopWordThreshold() const {
    return stopWordThreshold;
}

bool Config::useColors() const {
    return colors;
}

std::size_t Config::getBarWidth() const {
    return barWidth;
}

std::size_t Config::getTopTerms() const {
    return topTerms;
}

std::size_t Config::getSampleLength() const {
    return sampleLength;
}

int Config::getDemoWindow() const {
    return demoWindow;
}

int Config::getDemoDistance() const {
    return demoDistance;
}

int Config::getPhraseDistance() const {
    return phraseDistance;
}

int Config::getDensityWindow() const {
    return densityWindow;
}

const std::map<std::string, std::string>& Config::getEquivalences() const {
    return equivalences;
}

bool Config::isDocument(const std::string& path) const {
    return std::filesystem::path(path).extension().string() == documentExtension;
}

std::ostream& operator<<(std::ostream& os, const Config& config) {
    os << "typo=" << config.maxTypo << " raza=" << config.radius << " pozitii=" << config.maxPositions
       << " culori=" << (config.colors ? "da" : "nu") << " documente=*" << config.documentExtension;
    return os;
}