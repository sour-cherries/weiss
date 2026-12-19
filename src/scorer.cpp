//
// Created by patri on 24.11.2026.
//

#include "scorer.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>

ScoreContext::ScoreContext(int totalDocs_, int docsWithTerm_, int docLen_, double avgDocLen_)
    : totalDocs(totalDocs_), docsWithTerm(docsWithTerm_), docLen(docLen_), avgDocLen(avgDocLen_) {
}

int Scorer::computedScores = 0;

Scorer::Scorer(const std::string& name_)
    : name(name_) {
}

Scorer::Scorer(const Scorer& other)
    : name(other.name) {
}

Scorer& Scorer::operator=(const Scorer& other) {
    if (this != &other) {
        name = other.name;
    }
    return *this;
}

Scorer::~Scorer() {
}

double Scorer::score(const Entry& entry, const ScoreContext& ctx) const {
    if (ctx.totalDocs <= 0 || ctx.docsWithTerm <= 0 || ctx.docLen <= 0) {
        return 0.0;
    }
    computedScores++;
    return computeScore(entry, ctx);
}

int Scorer::getComputedScores() {
    return computedScores;
}

bool Scorer::hasName(const std::string& wanted) const {
    return name == wanted;
}

void Scorer::print(std::ostream& os) const {
    os << "Scorer [" << name << " ~ ";
    printDetails(os);
    os << "]";
}

std::ostream& operator<<(std::ostream& os, const Scorer& scorer) {
    scorer.print(os);
    return os;
}

BM25Scorer::BM25Scorer()
    : Scorer("bm25") {
}

double BM25Scorer::computeScore(const Entry& entry, const ScoreContext& ctx) const {
    if (ctx.avgDocLen <= 0.0) {
        return 0.0;
    }
    double idf = std::log1p(static_cast<double>(ctx.totalDocs) / ctx.docsWithTerm);
    double tf = static_cast<double>(entry.getFreq());
    double norm = 1.0 - B + B * (static_cast<double>(ctx.docLen) / ctx.avgDocLen);
    return idf * (tf * (K1 + 1.0)) / (tf + K1 * norm);
}

void BM25Scorer::printDetails(std::ostream& os) const {
    os << "tine cont de lungimea documentului si de raritatea termenului";
}

std::unique_ptr<Scorer> BM25Scorer::clone() const {
    return std::make_unique<BM25Scorer>(*this);
}

TfIdfScorer::TfIdfScorer()
    : Scorer("tfidf") {
}

double TfIdfScorer::computeScore(const Entry& entry, const ScoreContext& ctx) const {
    double idf = std::log1p(static_cast<double>(ctx.totalDocs) / ctx.docsWithTerm);
    double tf = static_cast<double>(entry.getFreq()) / ctx.docLen;
    return tf * idf;
}

void TfIdfScorer::printDetails(std::ostream& os) const {
    os << "densitatea cuvantului in document inmultita cu raritatea lui";
}

std::unique_ptr<Scorer> TfIdfScorer::clone() const {
    return std::make_unique<TfIdfScorer>(*this);
}

FrequencyScorer::FrequencyScorer()
    : Scorer("freq"), limit(0) {
}

double FrequencyScorer::computeScore(const Entry& entry, const ScoreContext&) const {
    int freq = entry.getFreq();
    if (limit > 0 && freq > limit) {
        freq = limit;
    }
    return static_cast<double>(freq);
}

void FrequencyScorer::printDetails(std::ostream& os) const {
    os << "doar de cate ori apare cuvantul in document";
    if (limit > 0) {
        os << ", maxim " << limit << " aparitii numarate";
    }
}

std::unique_ptr<Scorer> FrequencyScorer::clone() const {
    return std::make_unique<FrequencyScorer>(*this);
}

void FrequencyScorer::setLimit(int newLimit) {
    limit = newLimit;
}

PositionScorer::PositionScorer()
    : Scorer("pozitie") {
}

double PositionScorer::computeScore(const Entry& entry, const ScoreContext& ctx) const {
    double idf = std::log1p(static_cast<double>(ctx.totalDocs) / ctx.docsWithTerm);
    double early = 1.0 - static_cast<double>(entry.getFirstPos()) / ctx.docLen;
    return idf * early;
}

void PositionScorer::printDetails(std::ostream& os) const {
    os << "cu cat cuvantul apare mai la inceput, cu atat scorul e mai mare";
}

std::unique_ptr<Scorer> PositionScorer::clone() const {
    return std::make_unique<PositionScorer>(*this);
}

DensityScorer::DensityScorer(int window_)
    : Scorer("densitate"), window(window_) {
    if (window <= 0) {
        throw DataError("fereastra pentru densitate trebuie sa fie pozitiva, ai dat " + std::to_string(window));
    }
}

double DensityScorer::computeScore(const Entry& entry, const ScoreContext& ctx) const {
    int start = entry.getBestWindowStart(window);
    if (start < 0) {
        return 0.0;
    }

    int inFereastra = 0;
    for (int p : entry.getPos()) {
        if (p >= start && p < start + window) {
            inFereastra++;
        }
    }

    double idf = std::log1p(static_cast<double>(ctx.totalDocs) / ctx.docsWithTerm);
    double densitate = static_cast<double>(inFereastra) / window;
    return idf * densitate;
}

void DensityScorer::printDetails(std::ostream& os) const {
    os << "cate aparitii are cea mai densa zona de " << window << " cuvinte, inmultit cu raritatea";
}

std::unique_ptr<Scorer> DensityScorer::clone() const {
    return std::make_unique<DensityScorer>(*this);
}

CoverageScorer::CoverageScorer()
    : Scorer("acoperire") {
}

double CoverageScorer::computeScore(const Entry& entry, const ScoreContext& ctx) const {
    const std::vector<int>& pozitii = entry.getPos();
    if (pozitii.empty()) {
        return 0.0;
    }
    double idf = std::log1p(static_cast<double>(ctx.totalDocs) / ctx.docsWithTerm);
    double intindere = static_cast<double>(pozitii.back() - pozitii.front() + 1) / ctx.docLen;
    return idf * std::min(intindere, 1.0);
}

void CoverageScorer::printDetails(std::ostream& os) const {
    os << "cat din document e intre prima si ultima aparitie, inmultit cu raritatea";
}

std::unique_ptr<Scorer> CoverageScorer::clone() const {
    return std::make_unique<CoverageScorer>(*this);
}

ShortDocScorer::ShortDocScorer()
    : Scorer("scurt") {
}

double ShortDocScorer::computeScore(const Entry& entry, const ScoreContext& ctx) const {
    double idf = std::log1p(static_cast<double>(ctx.totalDocs) / ctx.docsWithTerm);
    double scurtime = ctx.avgDocLen / (ctx.avgDocLen + ctx.docLen);
    return idf * entry.getFreq() * scurtime;
}

void ShortDocScorer::printDetails(std::ostream& os) const {
    os << "aparitiile inmultite cu raritatea, dar documentele scurte sunt avantajate";
}

std::unique_ptr<Scorer> ShortDocScorer::clone() const {
    return std::make_unique<ShortDocScorer>(*this);
}