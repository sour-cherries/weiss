#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "doc.h"
#include "entry.h"
#include "tokenizer.h"
#include "index.h"
#include "ranker.h"
#include "exceptions.h"
#include "config.h"

int main() {
    Document d1(1, "Curs POO", "assets/doc1.txt", "Programare orientata pe obiecte in C++.\nLinia doi cu programare.");
    assert(d1.getId() == 1);
    assert(d1.getTitle() == "Curs POO");
    assert(d1.getPath() == "assets/doc1.txt");
    assert(!d1.getContent().empty());
    assert(!d1.getSnippet("programare", 10).empty());
    assert(d1.getLineOf("Linia") > 0);
    assert(d1.getLineOf("inexistent") < 0);
    assert(d1.countOccurrences("programare") >= 1);
    assert(d1.countOccurrences("inexistent") == 0);

    Document dCopy(d1);
    assert(dCopy.getId() == 1);
    assert(dCopy.getPath() == "assets/doc1.txt");

    Document dAssign(2, "Temp", "temp.txt", "alt continut");
    dAssign = d1;
    Document& dRef = dAssign;
    dAssign = dRef;
    assert(dAssign.getId() == 1);
    assert(dAssign.getTitle() == "Curs POO");

    {
        std::ofstream out("temp_test_doc.txt");
        out << "Continut citit din fisier.";
    }
    Document dFile = Document::fromFile(99, "temp_test_doc.txt");
    assert(dFile.getId() == 99);
    assert(!dFile.getContent().empty());
    std::remove("temp_test_doc.txt");

    std::ostringstream ossDoc;
    ossDoc << d1;
    assert(!ossDoc.str().empty());

    Entry e1(1, 2);
    e1.addPos(5);
    e1.addPos(12);
    assert(e1.getDocID() == 1);
    assert(e1.getFreq() == 3);
    assert(e1.getPos().size() == 3);
    assert(e1.getFirstPos() == 2);
    assert(e1.hasPos(5));
    assert(!e1.hasPos(99));

    Entry e2(1, 3);
    e2.addPos(7);
    auto phraseStarts = e1.getPhraseStarts(e2, 1);
    assert(phraseStarts.size() == 1 && phraseStarts[0] == 2);
    assert(e1.isFollowedBy(e2, 2));
    assert(e1.getBestWindowStart(5) >= 0);

    BM25Scorer bm25;
    TfIdfScorer tfidf;
    ScoreContext mediu(4, 2, 20, 20.0);
    ScoreContext scurt(4, 2, 10, 20.0);
    ScoreContext lung(4, 2, 40, 20.0);
    assert(std::abs(bm25.score(e1, mediu) - 1.726390739) < 1e-6);
    assert(bm25.score(e1, scurt) > bm25.score(e1, mediu));
    assert(bm25.score(e1, mediu) > bm25.score(e1, lung));
    assert(std::abs(tfidf.score(e1, mediu) - 0.164791843) < 1e-6);
    ScoreContext gol(4, 2, 0, 20.0);
    assert(bm25.score(e1, gol) == 0.0);

    std::ostringstream ossEntry;
    ossEntry << e1;
    assert(!ossEntry.str().empty());

    Tokenizer tok(" \n\t.,;:!?-", true, {"in", "pe", "cu", "si"}, {});
    auto tokens = tok.tokenize("Programare in C++, si POO!");
    assert(tokens.size() == 5);
    assert(tokens[0].first == "programare" && tokens[0].second == 0);
    assert(tok.countTokens("Programare in C++, si POO!") == 5);
    assert(tok.normalizeWord("  C++! ") == "c++");
    assert(tok.isStopWord("in"));
    assert(!tok.isStopWord("programare"));

    auto filtered = tok.removeStopWords("Programare in C++, si POO!");
    assert(filtered.size() == 3);
    assert(Tokenizer::joinTokens(filtered, "-") == "programare-c++-poo");
    assert(!tok.analyzeSample("Programare in C++", ", ").empty());

    std::ostringstream ossTok;
    ossTok << tok;
    assert(!ossTok.str().empty());

    const std::map<std::string, std::string> echivalente = {{"Ă", "a"}, {"ă", "a"}, {"Ț", "t"}, {"ț", "t"},
                                                             {"Ș", "s"}, {"ș", "s"}, {"â", "a"}, {"Î", "i"}, {"î", "i"}};
    Tokenizer tokRo(" \n\t.,;:!?-", true, {"Și"}, echivalente);
    auto tokensRo = tokRo.tokenize("Țară ȘTEFAN Și ÎNAINTE, mâine!");
    assert(tokensRo.size() == 5);
    assert(tokensRo[0].first == "tara" && tokensRo[1].first == "stefan");
    assert(tokensRo[3].first == "inainte" && tokensRo[4].first == "maine");
    assert(tokRo.isStopWord("ȘI") && tokRo.isStopWord("si"));
    assert(tokRo.normalizeWord("ȚARA") == tokRo.normalizeWord("țară"));
    assert(tokRo.normalizeWord("Caf\xE9") == "caf\xE9");

    bool badEquivalence = false;
    try {
        Tokenizer tokBad(" ", true, {}, {{"ab", "a"}});
    } catch (const DataError&) {
        badEquivalence = true;
    }
    assert(badEquivalence);

    InvIndex idx(tok);
    Document d2(2, "Algoritmi", "assets/doc2.txt", "Algoritmi si structuri de date in C++.");
    idx.addDoc(d1);
    idx.addDoc(d2);
    assert(idx.getDocCount() == 2);
    assert(idx.getDocuments().size() == 2);

    assert(idx.searchExact("c++").size() == 2);
    auto exactAlg = idx.searchExact("algoritmi");
    assert(exactAlg.size() == 1 && exactAlg[0] == 2);

    assert(!idx.fuzzySugg("programre", 2).empty());
    assert(idx.bestTypoMatch("programre", 2) == "programare");

    auto autoComp = idx.autocomplete("prog");
    assert(autoComp.size() == 1 && autoComp[0] == "programare");

    std::string usedTerm;
    auto smartRes = idx.smartSearch("algoritm", 2, usedTerm);
    assert(usedTerm == "algoritmi" && smartRes.size() == 1 && smartRes[0] == 2);

    auto resAnd = idx.searchAND({"programare", "c++"});
    assert(resAnd.size() == 1 && resAnd[0] == 1);
    assert(idx.searchOR({"programare", "algoritmi"}).size() == 2);

    auto resNot = idx.searchNOT("c++", "algoritmi");
    assert(resNot.size() == 1 && resNot[0] == 1);

    std::vector<std::string> termsUsed;
    auto resQuery = idx.searchQuery("programare and c++", 2, termsUsed);
    assert(resQuery.size() == 1 && resQuery[0] == 1 && !termsUsed.empty());

    termsUsed.clear();
    auto resParen = idx.searchQuery("(algoritmi or obiecte) and programare", 2, termsUsed);
    assert(resParen.size() == 1 && resParen[0] == 1 && termsUsed.size() == 3);

    termsUsed.clear();
    auto resPrio = idx.searchQuery("algoritmi or obiecte and date", 2, termsUsed);
    assert(resPrio.size() == 1 && resPrio[0] == 2);

    termsUsed.clear();
    auto resAndNot = idx.searchQuery("c++ and not (algoritmi or date)", 2, termsUsed);
    assert(resAndNot.size() == 1 && resAndNot[0] == 1);

    assert(idx.parseQuery("algoritmi or obiecte and date").describe() == "algoritmi or (obiecte and date)");
    assert(idx.parseQuery("(algoritmi or obiecte) date").describe() == "(algoritmi or obiecte) or date");
    assert(idx.parseQuery("programare").describe() == "programare");
    assert(!idx.parseQuery("programare").hasOperators());

    std::ostringstream ossQuery;
    ossQuery << idx.parseQuery("c++ not date");
    assert(ossQuery.str() == "c++ not date");

    termsUsed.clear();
    auto resPhraseQuery = idx.searchQuery("\"orientata pe obiecte\"", 2, termsUsed);
    assert(resPhraseQuery.size() == 1 && resPhraseQuery[0] == 1 && termsUsed.size() == 2);
    assert(idx.searchQuery("\"obiecte orientata\"", 2, termsUsed).empty());
    assert(idx.searchQuery("\"programre orientata\"", 2, termsUsed).size() == 1);

    auto resExactPhrase = idx.searchExactPhrase({"structuri", "", "date"});
    assert(resExactPhrase.size() == 1 && resExactPhrase[0] == 2);
    assert(idx.searchExactPhrase({"date", "structuri"}).empty());

    termsUsed.clear();
    auto resPrefix = idx.searchQuery("prog*", 2, termsUsed);
    assert(resPrefix.size() == 1 && resPrefix[0] == 1 && termsUsed.size() == 1 && termsUsed[0] == "programare");
    assert(idx.searchQuery("alg* or obiecte", 2, termsUsed).size() == 2);
    assert(idx.searchQuery("stru* and c++", 2, termsUsed).size() == 1);
    assert(idx.searchQuery("zzz*", 2, termsUsed).empty());

    assert(idx.parseQuery("\"orientata pe obiecte\" or alg*").describe() == "\"orientata pe obiecte\" or alg*");
    assert(idx.parseQuery("(\"structuri de date\" prog*) and c++").describe()
           == "(\"structuri de date\" or prog*) and c++");

    const std::vector<std::string> badQueries = {"(programare and", "programare)", "not c++", "c++ or", "()",
                                                 "\"programare", "\"\"", "*", "prog *", "(alg)*"};
    for (const auto& bad : badQueries) {
        bool threw = false;
        try {
            idx.parseQuery(bad);
        } catch (const CommandError&) {
            threw = true;
        }
        assert(threw);
    }

    auto resPhrase = idx.searchPhrase("programare", "orientata", 1);
    assert(resPhrase.size() == 1 && resPhrase[0] == 1);

    auto resProx = idx.searchProximity("programare", "c++", 6);
    assert(resProx.size() == 1 && resProx[0] == 1);

    BM25Scorer bm25Test;
    Ranker rankerTest(bm25Test);
    auto resRanked = rankerTest.rank(idx, {"programare"});
    assert(!resRanked.empty() && resRanked[0].first == 1 && resRanked[0].second > 0.0);

    assert(!idx.locateTerm(1, "programare", 5, 2).empty());
    assert(!idx.describeDoc(1, {"programare", "c++"}, 5, 2).empty());

    assert(idx.getTermTotalFreq("programare") == 2);
    assert(idx.getTermDocFreq("c++") == 2);
    assert(!idx.getMostFrequentTerm().empty());
    assert(idx.getDocUniqueTerms(1) > 0);
    assert(idx.getDocTotalWords(1) > 0);
    assert(!idx.getTopTermsInDoc(1, 2).empty());
    assert(!idx.getIndexSummary().empty());

    std::ostringstream ossIdx;
    ossIdx << idx;
    assert(!ossIdx.str().empty());

    {
        std::ofstream out("temp_config.json");
        out << R"({"typo": 1, "raza": 20, "pozitii": 3, "culori": false, "pragStopWords": 0.05,
                  "latimeBara": 30, "topTermeni": 4, "lungimeMostra": 50, "fereastraDemo": 8,
                  "distantaDemo": 4, "distantaFraza": 1, "fereastraDensitate": 6, "extensieDocumente": ".txt",
                  "echivalente": {"Ț": "t", "ț": "t"}})";
    }
    Config config("temp_config.json");
    assert(config.getMaxTypo() == 1 && config.getRadius() == 20 && !config.useColors());
    assert(config.getDensityWindow() == 6);
    assert(config.getEquivalences().size() == 2 && config.getEquivalences().at("Ț") == "t");
    assert(config.isDocument("assets/jwt.txt") && !config.isDocument("assets/config.json"));
    config.set("typo", 3);
    assert(config.getMaxTypo() == 3);

    bool unknownSetting = false;
    try {
        config.set("nimic", 1);
    } catch (const CommandError&) {
        unknownSetting = true;
    }
    assert(unknownSetting);

    {
        std::ofstream out("temp_config.json");
        out << R"({"typo": -1})";
    }
    bool badValue = false;
    try {
        Config badConfig("temp_config.json");
    } catch (const DataError&) {
        badValue = true;
    }
    assert(badValue);
    std::remove("temp_config.json");

    bool missingFile = false;
    try {
        Config missing("nu_exista.json");
    } catch (const FileError&) {
        missingFile = true;
    }
    assert(missingFile);

    return 0;
}