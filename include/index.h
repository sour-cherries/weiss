//
// Created by patri on 29.10.2026.
//

#ifndef OOP_INDEX_H
#define OOP_INDEX_H

#include "doc.h"
#include "tokenizer.h"
#include "entry.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>

class InvIndex;

class Query {
private:
    enum class TokenType : std::uint8_t {
        Word,
        Phrase,
        Prefix,
        And,
        Or,
        Not,
        Open,
        Close
    };

    struct Token {
        TokenType type = TokenType::Word;
        std::string text;
    };

    struct Operand {
        bool valid = false;
        std::vector<int> docs;
    };

    static constexpr int PRIORITY_OR = 1;
    static constexpr int PRIORITY_AND = 2;
    static constexpr std::size_t MAX_PREFIX_TERMS = 20;

    std::vector<Token> postfix;

    static std::vector<Token> splitTokens(const std::string& expr, const Tokenizer& tok);
    static void addWords(std::vector<Token>& tokens, const std::string& segment, const Tokenizer& tok);
    static void addPhrase(std::vector<Token>& tokens, const std::string& segment, const Tokenizer& tok);
    static bool isOperand(TokenType type);
    static std::vector<Token> normalizeOperators(const std::vector<Token>& tokens);
    static bool isOperator(TokenType type);
    static int priority(TokenType type);
    static Operand combine(const Operand& left, TokenType op, const Operand& right);
    static Operand evaluateWord(const Token& token, const InvIndex& idx, int maxDist,
                                std::vector<std::string>& termsUsed);
    static Operand evaluatePhrase(const Token& token, const InvIndex& idx, int maxDist,
                                  std::vector<std::string>& termsUsed);
    static Operand evaluatePrefix(const Token& token, const InvIndex& idx, std::vector<std::string>& termsUsed);
    void buildPostfix(const std::vector<Token>& tokens);

public:
    Query(const std::string& expr, const Tokenizer& tok);

    bool hasOperators() const;
    std::vector<int> evaluate(const InvIndex& idx, int maxDist, std::vector<std::string>& termsUsed) const;
    std::string describe() const;

    friend std::ostream& operator<<(std::ostream& os, const Query& query);
};

class InvIndex {
private:
    Tokenizer tokenizer;
    std::vector<Document> documents;
    std::unordered_map<std::string, std::vector<Entry>> dictionary;

    static int leveninDist(const std::string& s1, const std::string& s2);
    static int sumFreq(const std::vector<Entry>& entries);
    static const Entry* findEntryInDoc(const std::vector<Entry>& entries, int docID);


public:
    explicit InvIndex(const Tokenizer& tok);

    void addDoc(const Document& doc);

    const Document* findDocById(int docID) const;
    const std::vector<Entry>* findEntries(const std::string& term) const;

    std::vector<int> searchExact(const std::string& term) const;
    std::vector<std::string> fuzzySugg(const std::string& typo, int maxDist) const;
    std::string bestTypoMatch(const std::string& typo, int maxDist) const;
    std::vector<std::string> autocomplete(const std::string& prefix) const;
    std::vector<int> smartSearch(const std::string& query, int maxDist, std::string& usedTerm) const;

    std::vector<int> searchAND(const std::vector<std::string>& terms) const;
    std::vector<int> searchOR(const std::vector<std::string>& terms) const;
    std::vector<int> searchNOT(const std::string& includeTerm, const std::string& excludeTerm) const;
    Query parseQuery(const std::string& expr) const;
    std::vector<int> searchQuery(const std::string& expr, int maxDist, std::vector<std::string>& termsUsed) const;

    std::vector<int> searchPhrase(const std::string& firstWord, const std::string& secondWord, int offset) const;
    std::vector<int> searchExactPhrase(const std::vector<std::string>& words) const;
    std::vector<int> searchProximity(const std::string& w1, const std::string& w2, int maxDist) const;

    std::string locateTerm(int docID, const std::string& term, std::size_t radius, std::size_t maxShown) const;
    std::string describeDoc(int docID, const std::vector<std::string>& terms,std::size_t radius, std::size_t maxShown) const;

    int getTermTotalFreq(const std::string& term) const;
    int getTermDocFreq(const std::string& term) const;
    std::string getMostFrequentTerm() const;
    int getDocUniqueTerms(int docID) const;
    int getDocTotalWords(int docID) const;
    std::vector<std::string> getTopTermsInDoc(int docID, std::size_t topN) const;
    std::string getIndexSummary() const;

    std::size_t getDocCount() const;
    const std::vector<Document>& getDocuments() const;

    friend std::ostream& operator<<(std::ostream& os, const InvIndex& idx);
};

#endif //OOP_INDEX_H