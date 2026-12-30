#include "tests/LineBufferTests.hpp"

#include "infra/LineBuffer.hpp"

#include <string>
#include <vector>

bool hasOnlyLine(const std::vector<ReceivedLine>& lines, const std::string& expectedText) {
    return lines.size() == 1 && !lines[0].isTooLong && lines[0].text == expectedText;
}

bool hasOnlyTooLongLine(const std::vector<ReceivedLine>& lines) {
    return lines.size() == 1 && lines[0].isTooLong && lines[0].text.empty();
}

void testLineInOnePiece(TestRunner& runner) {
    LineBuffer buffer(100);
    std::vector<ReceivedLine> lines = buffer.addBytes("{\"ready\": true}\n");

    runner.check(hasOnlyLine(lines, "{\"ready\": true}"),
                 "Lignes : un message recu en un seul morceau, sans son retour a la ligne");
}

void testLineInSeveralPieces(TestRunner& runner) {
    LineBuffer buffer(100);

    runner.check(buffer.addBytes("{\"type\":\"TURN").empty(), "Lignes : un debut de message ne rend rien");
    runner.check(buffer.addBytes("_STATE\"").empty(), "Lignes : un message toujours incomplet ne rend rien");
    runner.check(hasOnlyLine(buffer.addBytes("}\n"), "{\"type\":\"TURN_STATE\"}"),
                 "Lignes : les morceaux sont recolles quand le message est complet");
}

void testLineReceivedByteByByte(TestRunner& runner) {
    LineBuffer buffer(100);

    runner.check(buffer.addBytes("o").empty(), "Lignes : octet par octet, premier octet");
    runner.check(buffer.addBytes("k").empty(), "Lignes : octet par octet, deuxieme octet");
    runner.check(hasOnlyLine(buffer.addBytes("\n"), "ok"),
                 "Lignes : octet par octet, le retour a la ligne seul termine le message");
}

void testSeveralLinesInOnePiece(TestRunner& runner) {
    LineBuffer buffer(100);
    std::vector<ReceivedLine> lines = buffer.addBytes("un\ndeux\ntro");

    runner.check(lines.size() == 2 && lines[0].text == "un" && lines[1].text == "deux",
                 "Lignes : plusieurs messages dans une lecture sont rendus dans l'ordre");
    runner.check(hasOnlyLine(buffer.addBytes("is\n"), "trois"),
                 "Lignes : le debut du message suivant est garde pour la lecture suivante");
}

void testEmptyInputAndEmptyLine(TestRunner& runner) {
    LineBuffer buffer(100);

    runner.check(buffer.addBytes("").empty(), "Lignes : aucun octet recu ne rend rien");
    runner.check(hasOnlyLine(buffer.addBytes("\n"), ""), "Lignes : une ligne vide est rendue");
}

void testContentIsNotChanged(TestRunner& runner) {
    LineBuffer buffer(100);
    std::string firstHalfOfAccent = "\xC3";
    std::string secondHalfOfAccent = "\xA9";

    buffer.addBytes("caf" + firstHalfOfAccent);
    runner.check(hasOnlyLine(buffer.addBytes(secondHalfOfAccent + "\n"), "caf" + firstHalfOfAccent + secondHalfOfAccent),
                 "Lignes : un accent coupe en deux entre deux lectures est reconstitue");

    std::string unusualText = " a\r\tb ";
    unusualText += '\0';
    runner.check(hasOnlyLine(buffer.addBytes(unusualText + "\n"), unusualText),
                 "Lignes : espaces, tabulation, retour chariot et octet nul sont conserves");
}

void testMaximumSize(TestRunner& runner) {
    LineBuffer buffer(5);

    runner.check(hasOnlyLine(buffer.addBytes("12345\n"), "12345"),
                 "Taille : une ligne de la taille maximale est acceptee");
    runner.check(hasOnlyTooLongLine(buffer.addBytes("123456\n")),
                 "Taille : avec un octet de plus, elle est trop longue et son texte n'est pas rendu");
}

void testMaximumSizeInSeveralPieces(TestRunner& runner) {
    LineBuffer buffer(5);

    runner.check(buffer.addBytes("12345").empty(), "Taille en morceaux : la limite n'est pas encore depassee");
    runner.check(hasOnlyTooLongLine(buffer.addBytes("6")),
                 "Taille en morceaux : signalee des le depassement, sans attendre le retour a la ligne");
}

void testReadingRestartsAfterTooLongLine(TestRunner& runner) {
    LineBuffer buffer(5);
    std::vector<ReceivedLine> lines = buffer.addBytes("avant\nbeaucoup trop long\napres\n");

    runner.check(lines.size() == 3, "Reprise : une ligne trop longue n'est signalee qu'une fois");
    if (lines.size() != 3) {
        return;
    }

    runner.check(!lines[0].isTooLong && lines[0].text == "avant", "Reprise : la ligne d'avant est intacte");
    runner.check(lines[1].isTooLong, "Reprise : la ligne trop longue est signalee a sa place");
    runner.check(!lines[2].isTooLong && lines[2].text == "apres", "Reprise : la ligne d'apres est intacte");
}

void testFloodWithoutEndOfLine(TestRunner& runner) {
    LineBuffer buffer(1024);
    std::string flood(1000000, 'x');

    runner.check(hasOnlyTooLongLine(buffer.addBytes(flood)),
                 "Inondation : un million d'octets sans retour a la ligne sont signales une seule fois");
    runner.check(buffer.addBytes(flood).empty(), "Inondation : la suite est jetee sans nouveau signalement");
    runner.check(hasOnlyLine(buffer.addBytes("\nok\n"), "ok"),
                 "Inondation : la lecture reprend apres le retour a la ligne suivant");
}

void testClear(TestRunner& runner) {
    LineBuffer buffer(5);

    buffer.addBytes("abc");
    buffer.clear();
    runner.check(hasOnlyLine(buffer.addBytes("de\n"), "de"),
                 "Vidage : le morceau restant ne se melange pas au message suivant");

    buffer.addBytes("trop long");
    buffer.clear();
    runner.check(hasOnlyLine(buffer.addBytes("ok\n"), "ok"),
                 "Vidage : la ligne trop longue en cours est oubliee");
}

void runLineBufferTests(TestRunner& runner) {
    testLineInOnePiece(runner);
    testLineInSeveralPieces(runner);
    testLineReceivedByteByByte(runner);
    testSeveralLinesInOnePiece(runner);
    testEmptyInputAndEmptyLine(runner);
    testContentIsNotChanged(runner);
    testMaximumSize(runner);
    testMaximumSizeInSeveralPieces(runner);
    testReadingRestartsAfterTooLongLine(runner);
    testFloodWithoutEndOfLine(runner);
    testClear(runner);
}
