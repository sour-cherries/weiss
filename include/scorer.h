//
// Created by patri on 24.11.2026.
//

#ifndef OOP_SCORER_H
#define OOP_SCORER_H

#include "entry.h"

#include <iostream>
#include <memory>
#include <string>

struct ScoreContext {
    int totalDocs;
    int docsWithTerm;
    int docLen;
    double avgDocLen;

    ScoreContext(int totalDocs, int docsWithTerm, int docLen, double avgDocLen);
};

class Scorer {
private:
    std::string name;
    static int computedScores;

    virtual double computeScore(const Entry& entry, const ScoreContext& ctx) const = 0;
    virtual void printDetails(std::ostream& os) const = 0;

protected:
    Scorer(const Scorer& other);
    Scorer& operator=(const Scorer& other);

public:
    explicit Scorer(const std::string& name);
    virtual ~Scorer();

    virtual std::unique_ptr<Scorer> clone() const = 0;

    double score(const Entry& entry, const ScoreContext& ctx) const;
    bool hasName(const std::string& wanted) const;
    static int getComputedScores();
    void print(std::ostream& os) const;

    friend std::ostream& operator<<(std::ostream& os, const Scorer& scorer);
};

class BM25Scorer : public Scorer {
private:
    static constexpr double K1 = 1.2;
    static constexpr double B = 0.75;

    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    BM25Scorer();

    std::unique_ptr<Scorer> clone() const override;
};

class TfIdfScorer : public Scorer {
private:
    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    TfIdfScorer();

    std::unique_ptr<Scorer> clone() const override;
};

class FrequencyScorer : public Scorer {
private:
    int limit;

    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    FrequencyScorer();

    std::unique_ptr<Scorer> clone() const override;
    void setLimit(int newLimit);
};

class PositionScorer : public Scorer {
private:
    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    PositionScorer();

    std::unique_ptr<Scorer> clone() const override;
};

class DensityScorer : public Scorer {
private:
    int window;

    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    explicit DensityScorer(int window);

    std::unique_ptr<Scorer> clone() const override;
};

class CoverageScorer : public Scorer {
private:
    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    CoverageScorer();

    std::unique_ptr<Scorer> clone() const override;
};

class ShortDocScorer : public Scorer {
private:
    double computeScore(const Entry& entry, const ScoreContext& ctx) const override;
    void printDetails(std::ostream& os) const override;

public:
    ShortDocScorer();

    std::unique_ptr<Scorer> clone() const override;
};

#endif //OOP_SCORER_H