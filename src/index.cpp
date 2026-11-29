//
// Created by patri on 29.10.2026.
//
#include "index.h"
#include "exceptions.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <sstream>

InvIndex::InvIndex(const Tokenizer& tok)
    : tokenizer(tok) {
}

int InvIndex::leveninDist(const std::string& s1, const std::string& s2) {
    const std::size_t m = s1.size();
    const std::size_t n = s2.size();

    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));

    for (std::size_t i = 0; i <= m; ++i) {
        dp[i][0] = static_cast<int>(i);
    }

    for (std::size_t j = 1; j <= n; ++j) {
        dp[0][j] = static_cast<int>(j);
    }

    for (std::size_t i = 1; i <= m; ++i) {
        for (std::size_t j = 1; j <= n; ++j) {
            if (s1[i - 1] == s2[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1];
            } else {
                dp[i][j] = 1 + std::min({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]});
            }
        }
    }

    return dp[m][n];
}

int InvIndex::sumFreq(const std::vector<Entry>& entries) {
    int total = 0;
    for (const auto& entry : entries) {
        total += entry.getFreq();
    }
    return total;
}

const Entry* InvIndex::findEntryInDoc(const std::vector<Entry>& entries, int docID) {
    for (const auto& entry : entries) {
        if (entry.getDocID() == docID) {
            return &entry;
        }
    }
    return nullptr;
}

const Document* InvIndex::findDocById(int docID) const {
    for (const auto& doc : documents) {
        if (doc.getId() == docID) {
            return &doc;
        }
    }
    return nullptr;
}

const std::vector<Entry>* InvIndex::findEntries(const std::string& term) const {
    std::string clean = tokenizer.normalizeWord(term);
    if (clean.empty()) {
        return nullptr;
    }
    auto it = dictionary.find(clean);
    if (it == dictionary.end()) {
        return nullptr;
    }
    return &it->second;
}

void InvIndex::addDoc(const Document& doc) {
    if (findDocById(doc.getId()) != nullptr) {
        throw IndexError("exista deja un document cu id " + std::to_string(doc.getId()));
    }
    documents.push_back(doc);

    std::vector<std::pair<std::string, int>> tokens = tokenizer.tokenize(doc.getContent());

    for (const auto& tokenPair : tokens) {
        const std::string& word = tokenPair.first;
        int pos = tokenPair.second;

        if (tokenizer.isStopWord(word)) {
            continue;
        }

        std::vector<Entry>& entries = dictionary[word];
        bool foundDoc = false;

        for (auto& entry : entries) {
            if (entry.getDocID() == doc.getId()) {
                entry.addPos(pos);
                foundDoc = true;
                break;
            }
        }

        if (!foundDoc) {
            entries.emplace_back(doc.getId(), pos);
        }
    }
}

std::vector<int> InvIndex::searchExact(const std::string& term) const {
    std::vector<int> result;
    const std::vector<Entry>* entries = findEntries(term);
    if (entries == nullptr) {
        return result;
    }
    for (const auto& entry : *entries) {
        result.push_back(entry.getDocID());
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::string> InvIndex::fuzzySugg(const std::string& typo, int maxDist) const {
    std::vector<std::string> suggestions;
    std::string cleanTerm = tokenizer.normalizeWord(typo);
    if (cleanTerm.empty()) {
        return suggestions;
    }

    for (const auto& item : dictionary) {
        if (leveninDist(cleanTerm, item.first) <= maxDist) {
            suggestions.push_back(item.first);
        }
    }
    std::sort(suggestions.begin(), suggestions.end());
    return suggestions;
}

std::string InvIndex::bestTypoMatch(const std::string& typo, int maxDist) const {
    std::string cleanTerm = tokenizer.normalizeWord(typo);
    if (cleanTerm.empty()) {
        return "";
    }

    std::string bestWord;
    int bestDist = maxDist + 1;
    int bestTotalFreq = -1;

    for (const auto& item : dictionary) {
        int dist = leveninDist(cleanTerm, item.first);

        if (dist <= maxDist) {
            int totalFreq = sumFreq(item.second);

            if (dist < bestDist
                || (dist == bestDist && totalFreq > bestTotalFreq)
                || (dist == bestDist && totalFreq == bestTotalFreq && item.first < bestWord)) {
                bestDist = dist;
                bestTotalFreq = totalFreq;
                bestWord = item.first;
            }
        }
    }
    return bestWord;
}

std::vector<std::string> InvIndex::autocomplete(const std::string& prefix) const {
    std::vector<std::string> matches;
    std::string cleanPref = tokenizer.normalizeWord(prefix);
    if (cleanPref.empty()) {
        return matches;
    }

    for (const auto& item : dictionary) {
        const std::string& word = item.first;
        if (word.size() >= cleanPref.size() && word.compare(0, cleanPref.size(), cleanPref) == 0) {
            matches.push_back(word);
        }
    }
    std::sort(matches.begin(), matches.end());
    return matches;
}

std::vector<int> InvIndex::smartSearch(const std::string& query, int maxDist, std::string& usedTerm) const {
    usedTerm = tokenizer.normalizeWord(query);
    if (usedTerm.empty() || tokenizer.isStopWord(usedTerm)) {
        usedTerm = "";
        return {};
    }

    std::vector<int> exact = searchExact(usedTerm);
    if (!exact.empty()) {
        return exact;
    }

    std::string corrected = bestTypoMatch(usedTerm, maxDist);
    if (!corrected.empty()) {
        usedTerm = corrected;
        return searchExact(corrected);
    }

    return {};
}

std::vector<int> InvIndex::searchAND(const std::vector<std::string>& terms) const {
    if (terms.empty()) {
        return {};
    }

    std::vector<int> result = searchExact(terms[0]);
    for (std::size_t i = 1; i < terms.size(); ++i) {
        if (result.empty()) {
            break;
        }
        std::vector<int> current = searchExact(terms[i]);
        std::vector<int> intersection;
        for (int id : result) {
            if (std::find(current.begin(), current.end(), id) != current.end()) {
                intersection.push_back(id);
            }
        }
        result = intersection;
    }
    return result;
}

std::vector<int> InvIndex::searchOR(const std::vector<std::string>& terms) const {
    std::vector<int> result;
    for (const auto& term : terms) {
        std::vector<int> docs = searchExact(term);
        for (int id : docs) {
            if (std::find(result.begin(), result.end(), id) == result.end()) {
                result.push_back(id);
            }
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<int> InvIndex::searchNOT(const std::string& includeTerm, const std::string& excludeTerm) const {
    std::vector<int> incDocs = searchExact(includeTerm);
    std::vector<int> excDocs = searchExact(excludeTerm);
    std::vector<int> result;

    for (int id : incDocs) {
        if (std::find(excDocs.begin(), excDocs.end(), id) == excDocs.end()) {
            result.push_back(id);
        }
    }
    return result;
}

Query InvIndex::parseQuery(const std::string& expr) const {
    return Query(expr, tokenizer);
}

std::vector<int> InvIndex::searchQuery(const std::string& expr, int maxDist,
                                       std::vector<std::string>& termsUsed) const {
    return parseQuery(expr).evaluate(*this, maxDist, termsUsed);
}

std::vector<int> InvIndex::searchPhrase(const std::string& firstWord, const std::string& secondWord,
                                        int offset) const {
    std::vector<int> result;
    const std::vector<Entry>* entries1 = findEntries(firstWord);
    const std::vector<Entry>* entries2 = findEntries(secondWord);
    if (entries1 == nullptr || entries2 == nullptr) {
        return result;
    }

    for (const auto& e1 : *entries1) {
        const Entry* e2 = findEntryInDoc(*entries2, e1.getDocID());
        if (e2 != nullptr && !e1.getPhraseStarts(*e2, offset).empty()) {
            result.push_back(e1.getDocID());
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<int> InvIndex::searchExactPhrase(const std::vector<std::string>& words) const {
    std::vector<int> result;
    std::size_t first = 0;
    while (first < words.size() && words[first].empty()) {
        first++;
    }
    if (first == words.size()) {
        return result;
    }

    const std::vector<Entry>* firstEntries = findEntries(words[first]);
    if (firstEntries == nullptr) {
        return result;
    }

    for (const auto& entry : *firstEntries) {
        bool found = false;
        for (int p : entry.getPos()) {
            bool allMatch = true;
            for (std::size_t k = first + 1; k < words.size() && allMatch; ++k) {
                if (words[k].empty()) {
                    continue;
                }
                const std::vector<Entry>* others = findEntries(words[k]);
                const Entry* other = (others == nullptr) ? nullptr : findEntryInDoc(*others, entry.getDocID());
                allMatch = other != nullptr && other->hasPos(p + static_cast<int>(k - first));
            }
            if (allMatch) {
                found = true;
                break;
            }
        }
        if (found) {
            result.push_back(entry.getDocID());
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<int> InvIndex::searchProximity(const std::string& w1, const std::string& w2, int maxDist) const {
    std::vector<int> result;
    const std::vector<Entry>* entries1 = findEntries(w1);
    const std::vector<Entry>* entries2 = findEntries(w2);
    if (entries1 == nullptr || entries2 == nullptr || maxDist <= 0) {
        return result;
    }

    for (const auto& e1 : *entries1) {
        const Entry* e2 = findEntryInDoc(*entries2, e1.getDocID());
        if (e2 != nullptr && (e1.isFollowedBy(*e2, maxDist) || e2->isFollowedBy(e1, maxDist))) {
            result.push_back(e1.getDocID());
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::string InvIndex::locateTerm(int docID, const std::string& term,
                                 std::size_t radius, std::size_t maxShown) const {
    const std::vector<Entry>* entries = findEntries(term);
    if (entries == nullptr) {
        return "";
    }
    const Entry* entry = findEntryInDoc(*entries, docID);
    const Document* doc = findDocById(docID);
    if (entry == nullptr || doc == nullptr) {
        return "";
    }

    std::string cleanTerm = tokenizer.normalizeWord(term);
    const std::vector<int>& positions = entry->getPos();

    std::string posStr = "[";
    std::size_t limit = std::min(positions.size(), maxShown);
    for (std::size_t i = 0; i < limit; ++i) {
        posStr += "#" + std::to_string(positions[i] + 1);
        if (i + 1 < limit) {
            posStr += ", ";
        }
    }
    if (positions.size() > limit) {
        posStr += ", +" + std::to_string(positions.size() - limit) + " altele";
    }
    posStr += "]";

    return std::to_string(entry->getFreq()) + " aparitii | linia " + std::to_string(doc->getLineOf(cleanTerm))
           + " | pozitii: " + posStr
           + " (prima: cuvantul " + std::to_string(entry->getFirstPos() + 1)
           + " din " + std::to_string(getDocTotalWords(docID)) + ")"
           + " | context: " + doc->getSnippet(cleanTerm, radius);
}

std::string InvIndex::describeDoc(int docID, const std::vector<std::string>& terms,
                                  std::size_t radius, std::size_t maxShown) const {
    const Document* doc = findDocById(docID);
    if (doc == nullptr) {
        return "";
    }

    std::string res = "[" + doc->getTitle() + "] (" + doc->getPath() + ")\n";
    for (const auto& term : terms) {
        std::string loc = locateTerm(docID, term, radius, maxShown);
        if (!loc.empty()) {
            res += "    * " + term + ": " + loc + "\n";
        }
    }
    return res;
}

int InvIndex::getTermTotalFreq(const std::string& term) const {
    const std::vector<Entry>* entries = findEntries(term);
    if (entries == nullptr) {
        return 0;
    }
    return sumFreq(*entries);
}

int InvIndex::getTermDocFreq(const std::string& term) const {
    const std::vector<Entry>* entries = findEntries(term);
    if (entries == nullptr) {
        return 0;
    }
    return static_cast<int>(entries->size());
}

std::string InvIndex::getMostFrequentTerm() const {
    std::string bestTerm;
    int maxFreq = -1;

    for (const auto& item : dictionary) {
        int sum = sumFreq(item.second);
        if (sum > maxFreq || (sum == maxFreq && item.first < bestTerm)) {
            maxFreq = sum;
            bestTerm = item.first;
        }
    }
    return bestTerm;
}

int InvIndex::getDocUniqueTerms(int docID) const {
    int count = 0;
    for (const auto& item : dictionary) {
        if (findEntryInDoc(item.second, docID) != nullptr) {
            count++;
        }
    }
    return count;
}

int InvIndex::getDocTotalWords(int docID) const {
    const Document* doc = findDocById(docID);
    if (doc == nullptr) {
        return 0;
    }
    return tokenizer.countTokens(doc->getContent());
}

std::vector<std::string> InvIndex::getTopTermsInDoc(int docID, std::size_t topN) const {
    std::vector<std::pair<std::string, int>> freqs;
    for (const auto& item : dictionary) {
        const Entry* entry = findEntryInDoc(item.second, docID);
        if (entry != nullptr) {
            freqs.emplace_back(item.first, entry->getFreq());
        }
    }

    std::sort(freqs.begin(), freqs.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second > b.second;
        }
        return a.first < b.first;
    });

    std::vector<std::string> res;
    std::size_t limit = std::min(topN, freqs.size());
    for (std::size_t i = 0; i < limit; ++i) {
        res.push_back(freqs[i].first);
    }
    return res;
}

std::string InvIndex::getIndexSummary() const {
    return "Docs: " + std::to_string(documents.size())
           + " | Vocab: " + std::to_string(dictionary.size())
           + " | Top: " + getMostFrequentTerm();
}

std::size_t InvIndex::getDocCount() const {
    return documents.size();
}

const std::vector<Document>& InvIndex::getDocuments() const {
    return documents;
}

std::ostream& operator<<(std::ostream& os, const InvIndex& idx) {
    os << "=== Inv Index (Total documente: " << idx.documents.size()
       << ", Term unici: " << idx.dictionary.size() << ") ===\n";
    os << idx.tokenizer << "\n";

    os << "~~ Documente inregistrate ~~\n";
    for (const auto& doc : idx.documents) {
        os << " " << doc << "\n";
    }

    os << "~~ Index Term ~~\n";
    for (const auto& item : idx.dictionary) {
        os << " Term: '" << item.first << "' -> ";
        for (const auto& entry : item.second) {
            os << entry << " ";
        }
        os << "\n";
    }
    return os;
}


Query::Query(const std::string& expr, const Tokenizer& tok) {
    buildPostfix(normalizeOperators(splitTokens(expr, tok)));
}

std::vector<Query::Token> Query::splitTokens(const std::string& expr, const Tokenizer& tok) {
    std::vector<Token> tokens;
    std::string segment;
    bool inQuotes = false;

    for (std::size_t i = 0; i <= expr.size(); ++i) {
        const bool end = (i == expr.size());

        if (inQuotes) {
            if (end) {
                throw CommandError("lipseste ghilimeaua de inchidere");
            }
            if (expr[i] == '"') {
                addPhrase(tokens, segment, tok);
                segment.clear();
                inQuotes = false;
            } else {
                segment.push_back(expr[i]);
            }
            continue;
        }

        if (!end && expr[i] != '(' && expr[i] != ')' && expr[i] != '"' && expr[i] != '*') {
            segment.push_back(expr[i]);
            continue;
        }

        const bool glued = !segment.empty() && std::isspace(static_cast<unsigned char>(segment.back())) == 0;
        addWords(tokens, segment, tok);
        segment.clear();
        if (end) {
            break;
        }

        if (expr[i] == '*') {
            if (!glued || tokens.empty() || tokens.back().type != TokenType::Word) {
                throw CommandError("'*' se pune lipit la sfarsitul unui cuvant, ex: algo*");
            }
            tokens.back().type = TokenType::Prefix;
        } else if (expr[i] == '"') {
            inQuotes = true;
        } else {
            const TokenType type = (expr[i] == '(') ? TokenType::Open : TokenType::Close;
            tokens.push_back({type, std::string(1, expr[i])});
        }
    }
    return tokens;
}

void Query::addWords(std::vector<Token>& tokens, const std::string& segment, const Tokenizer& tok) {
    for (const auto& word : tok.tokenize(segment)) {
        if (word.first == "and") {
            tokens.push_back({TokenType::And, word.first});
        } else if (word.first == "or") {
            tokens.push_back({TokenType::Or, word.first});
        } else if (word.first == "not") {
            tokens.push_back({TokenType::Not, word.first});
        } else {
            tokens.push_back({TokenType::Word, word.first});
        }
    }
}

void Query::addPhrase(std::vector<Token>& tokens, const std::string& segment, const Tokenizer& tok) {
    std::vector<std::string> words;
    for (const auto& word : tok.tokenize(segment)) {
        words.push_back(word.first);
    }
    if (words.empty()) {
        throw CommandError("intre ghilimele trebuie sa fie cel putin un cuvant");
    }
    tokens.push_back({TokenType::Phrase, Tokenizer::joinTokens(words, " ")});
}

bool Query::isOperand(TokenType type) {
    return type == TokenType::Word || type == TokenType::Phrase || type == TokenType::Prefix;
}

std::vector<Query::Token> Query::normalizeOperators(const std::vector<Token>& tokens) {
    std::vector<Token> result;
    for (const auto& token : tokens) {
        if (token.type == TokenType::Not && !result.empty() && result.back().type == TokenType::And) {
            result.pop_back();
        }

        const bool startsOperand = isOperand(token.type) || token.type == TokenType::Open;
        const bool afterOperand = !result.empty()
                                  && (isOperand(result.back().type) || result.back().type == TokenType::Close);
        if (startsOperand && afterOperand) {
            result.push_back({TokenType::Or, "or"});
        }
        result.push_back(token);
    }
    return result;
}

bool Query::isOperator(TokenType type) {
    return type == TokenType::And || type == TokenType::Or || type == TokenType::Not;
}

int Query::priority(TokenType type) {
    if (type == TokenType::Or) {
        return PRIORITY_OR;
    }
    return PRIORITY_AND;
}

void Query::buildPostfix(const std::vector<Token>& tokens) {
    std::vector<Token> operators;
    bool expectOperand = true;

    for (const auto& token : tokens) {
        if (isOperand(token.type)) {
            postfix.push_back(token);
            expectOperand = false;
        } else if (token.type == TokenType::Open) {
            operators.push_back(token);
        } else if (token.type == TokenType::Close) {
            if (expectOperand) {
                throw CommandError("lipseste un cuvant inainte de ')'");
            }
            while (!operators.empty() && operators.back().type != TokenType::Open) {
                postfix.push_back(operators.back());
                operators.pop_back();
            }
            if (operators.empty()) {
                throw CommandError("paranteza ')' nu are pereche");
            }
            operators.pop_back();
        } else {
            if (expectOperand) {
                throw CommandError("lipseste un cuvant inainte de '" + token.text + "'");
            }
            while (!operators.empty() && isOperator(operators.back().type)
                   && priority(operators.back().type) >= priority(token.type)) {
                postfix.push_back(operators.back());
                operators.pop_back();
            }
            operators.push_back(token);
            expectOperand = true;
        }
    }

    if (expectOperand && !tokens.empty()) {
        throw CommandError("cautarea se termina brusc dupa '" + tokens.back().text + "'");
    }
    while (!operators.empty()) {
        if (operators.back().type == TokenType::Open) {
            throw CommandError("lipseste o paranteza ')'");
        }
        postfix.push_back(operators.back());
        operators.pop_back();
    }
}

Query::Operand Query::combine(const Operand& left, TokenType op, const Operand& right) {
    if (!right.valid) {
        return left;
    }
    if (!left.valid) {
        return op == TokenType::Not ? left : right;
    }

    Operand result{true, {}};
    if (op == TokenType::And) {
        std::set_intersection(left.docs.begin(), left.docs.end(), right.docs.begin(), right.docs.end(),
                              std::back_inserter(result.docs));
    } else if (op == TokenType::Not) {
        std::set_difference(left.docs.begin(), left.docs.end(), right.docs.begin(), right.docs.end(),
                            std::back_inserter(result.docs));
    } else {
        std::set_union(left.docs.begin(), left.docs.end(), right.docs.begin(), right.docs.end(),
                       std::back_inserter(result.docs));
    }
    return result;
}

Query::Operand Query::evaluateWord(const Token& token, const InvIndex& idx, int maxDist,
                                   std::vector<std::string>& termsUsed) {
    std::string used;
    Operand operand{false, idx.smartSearch(token.text, maxDist, used)};
    if (!used.empty()) {
        operand.valid = true;
        termsUsed.push_back(used);
    }
    return operand;
}

Query::Operand Query::evaluatePhrase(const Token& token, const InvIndex& idx, int maxDist,
                                     std::vector<std::string>& termsUsed) {
    std::vector<std::string> words;
    std::istringstream iss(token.text);
    std::string word;
    bool anyWord = false;
    while (iss >> word) {
        std::string used;
        idx.smartSearch(word, maxDist, used);
        if (!used.empty()) {
            anyWord = true;
            termsUsed.push_back(used);
        }
        words.push_back(used);
    }

    if (!anyWord) {
        return Operand{false, {}};
    }
    return Operand{true, idx.searchExactPhrase(words)};
}

Query::Operand Query::evaluatePrefix(const Token& token, const InvIndex& idx, std::vector<std::string>& termsUsed) {
    std::vector<std::string> matches = idx.autocomplete(token.text);
    if (matches.empty()) {
        termsUsed.push_back(token.text);
        return Operand{true, {}};
    }

    std::stable_sort(matches.begin(), matches.end(), [&idx](const std::string& a, const std::string& b) {
        return idx.getTermTotalFreq(a) > idx.getTermTotalFreq(b);
    });
    if (matches.size() > MAX_PREFIX_TERMS) {
        matches.resize(MAX_PREFIX_TERMS);
    }

    Operand result{true, {}};
    for (const auto& match : matches) {
        termsUsed.push_back(match);
        std::vector<int> docs = idx.searchExact(match);
        std::vector<int> merged;
        std::set_union(result.docs.begin(), result.docs.end(), docs.begin(), docs.end(),
                       std::back_inserter(merged));
        result.docs = merged;
    }
    return result;
}

bool Query::hasOperators() const {
    return postfix.size() > 1;
}

std::vector<int> Query::evaluate(const InvIndex& idx, int maxDist, std::vector<std::string>& termsUsed) const {
    std::vector<Operand> stack;

    for (const auto& token : postfix) {
        if (token.type == TokenType::Word) {
            stack.push_back(evaluateWord(token, idx, maxDist, termsUsed));
        } else if (token.type == TokenType::Phrase) {
            stack.push_back(evaluatePhrase(token, idx, maxDist, termsUsed));
        } else if (token.type == TokenType::Prefix) {
            stack.push_back(evaluatePrefix(token, idx, termsUsed));
        } else {
            const Operand right = stack.back();
            stack.pop_back();
            const Operand left = stack.back();
            stack.pop_back();
            stack.push_back(combine(left, token.type, right));
        }
    }

    if (stack.empty() || !stack.back().valid) {
        return {};
    }
    return stack.back().docs;
}

std::string Query::describe() const {
    std::vector<std::string> parts;
    for (const auto& token : postfix) {
        if (token.type == TokenType::Word) {
            parts.push_back(token.text);
        } else if (token.type == TokenType::Phrase) {
            parts.push_back("\"" + token.text + "\"");
        } else if (token.type == TokenType::Prefix) {
            parts.push_back(token.text + "*");
        } else {
            const std::string right = parts.back();
            parts.pop_back();
            const std::string left = parts.back();
            parts.pop_back();
            std::string group = "(";
            group += left;
            group += " " + token.text + " ";
            group += right;
            group += ")";
            parts.push_back(group);
        }
    }

    if (parts.empty()) {
        return "";
    }
    std::string result = parts.back();
    if (!isOperand(postfix.back().type)) {
        result = result.substr(1, result.size() - 2);
    }
    return result;
}

std::ostream& operator<<(std::ostream& os, const Query& query) {
    os << query.describe();
    return os;
}