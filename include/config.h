//
// Created by patri on 30.11.2026.
//

#ifndef OOP_CONFIG_H
#define OOP_CONFIG_H

#include <cstddef>
#include <iostream>
#include <map>
#include <string>

class Config {
private:
    int maxTypo;
    std::size_t radius;
    std::size_t maxPositions;
    double stopWordThreshold;
    bool colors;
    std::size_t barWidth;
    std::size_t topTerms;
    std::size_t sampleLength;
    int demoWindow;
    int demoDistance;
    int phraseDistance;
    int densityWindow;
    std::string documentExtension;
    std::map<std::string, std::string> equivalences;

public:
    explicit Config(const std::string& path);

    void set(const std::string& name, int value);

    int getMaxTypo() const;
    std::size_t getRadius() const;
    std::size_t getMaxPositions() const;
    double getStopWordThreshold() const;
    bool useColors() const;
    std::size_t getBarWidth() const;
    std::size_t getTopTerms() const;
    std::size_t getSampleLength() const;
    int getDemoWindow() const;
    int getDemoDistance() const;
    int getPhraseDistance() const;
    int getDensityWindow() const;
    const std::map<std::string, std::string>& getEquivalences() const;
    bool isDocument(const std::string& path) const;

    friend std::ostream& operator<<(std::ostream& os, const Config& config);
};

#endif //OOP_CONFIG_H