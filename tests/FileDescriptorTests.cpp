#include "tests/FileDescriptorTests.hpp"

#include "infra/FileDescriptor.hpp"
#include "infra/Signals.hpp"

#include <cerrno>
#include <cstdlib>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <utility>

struct TestPipe {
    int readEnd = -1;
    int writeEnd = -1;
};

TestPipe createTestPipe() {
    int ends[2];
    if (pipe(ends) != 0) {
        throw std::runtime_error("impossible de creer un tuyau de test");
    }

    TestPipe testPipe;
    testPipe.readEnd = ends[0];
    testPipe.writeEnd = ends[1];
    return testPipe;
}

bool isOpenInSystem(int descriptor) {
    return fcntl(descriptor, F_GETFD) != -1;
}

bool childProcessSeesDescriptor(int descriptor) {
    std::string command = "test -e /proc/self/fd/" + std::to_string(descriptor);
    int result = std::system(command.c_str());
    return result == 0;
}

std::string errorWhenSettingNonBlocking(int descriptor) {
    try {
        setNonBlocking(descriptor);
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

std::string errorWhenSettingCloseOnExec(int descriptor) {
    try {
        setCloseOnExec(descriptor);
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

void testEmptyDescriptor(TestRunner& runner) {
    FileDescriptor empty;
    runner.check(!empty.isOpen(), "Descripteur vide : il n'est pas ouvert");
    runner.check(empty.get() == -1, "Descripteur vide : son numero est -1");

    FileDescriptor failedOpening(-1);
    runner.check(!failedOpening.isOpen(), "Descripteur -1 (ouverture ratee) : il n'est pas ouvert");
}

void testDescriptorZeroIsValid(TestRunner& runner) {
    int savedStandardInput = dup(0);
    TestPipe testPipe = createTestPipe();
    dup2(testPipe.readEnd, 0);

    {
        FileDescriptor zero(0);
        runner.check(zero.isOpen(), "Numero 0 : c'est un vrai descripteur");
    }

    runner.check(!isOpenInSystem(0), "Numero 0 : il est bien ferme a la fin");

    dup2(savedStandardInput, 0);
    close(savedStandardInput);
    close(testPipe.readEnd);
    close(testPipe.writeEnd);
}

void testClosesAutomatically(TestRunner& runner) {
    TestPipe testPipe = createTestPipe();

    {
        FileDescriptor readEnd(testPipe.readEnd);
        runner.check(readEnd.isOpen() && isOpenInSystem(testPipe.readEnd),
                     "Fermeture automatique : le descripteur est ouvert pendant son utilisation");
    }

    runner.check(!isOpenInSystem(testPipe.readEnd),
                 "Fermeture automatique : il est ferme quand son proprietaire disparait");

    close(testPipe.writeEnd);
}

void testNeverClosesTwice(TestRunner& runner) {
    TestPipe firstPipe = createTestPipe();
    TestPipe secondPipe;

    {
        FileDescriptor firstReadEnd(firstPipe.readEnd);
        firstReadEnd.close();
        runner.check(!firstReadEnd.isOpen() && !isOpenInSystem(firstPipe.readEnd),
                     "close() : le descripteur est vraiment ferme");

        secondPipe = createTestPipe();
        runner.check(secondPipe.readEnd == firstPipe.readEnd,
                     "Double fermeture : Linux a bien reutilise le numero libere pour un autre tuyau");

        firstReadEnd.close();
        runner.check(isOpenInSystem(secondPipe.readEnd),
                     "Double fermeture : un deuxieme close() ne ferme pas l'autre tuyau");
    }

    runner.check(isOpenInSystem(secondPipe.readEnd),
                 "Double fermeture : la disparition apres close() ne ferme pas l'autre tuyau");

    close(firstPipe.writeEnd);
    close(secondPipe.readEnd);
    close(secondPipe.writeEnd);
}

void testMoveConstructorTransfersOwnership(TestRunner& runner) {
    TestPipe testPipe = createTestPipe();

    {
        FileDescriptor firstOwner(testPipe.readEnd);
        FileDescriptor newOwner(std::move(firstOwner));

        runner.check(!firstOwner.isOpen(), "Transmission : l'ancien proprietaire ne possede plus rien");
        runner.check(newOwner.get() == testPipe.readEnd, "Transmission : le nouveau proprietaire a le numero");
    }

    runner.check(!isOpenInSystem(testPipe.readEnd),
                 "Transmission : le descripteur est ferme une seule fois, par le nouveau proprietaire");

    close(testPipe.writeEnd);
}

void testMoveAssignmentTransfersOwnership(TestRunner& runner) {
    TestPipe testPipe = createTestPipe();
    FileDescriptor newOwner;

    {
        FileDescriptor firstOwner(testPipe.readEnd);
        newOwner = std::move(firstOwner);
        runner.check(!firstOwner.isOpen(), "Transmission par = : l'ancien proprietaire ne possede plus rien");
    }

    runner.check(isOpenInSystem(testPipe.readEnd),
                 "Transmission par = : la disparition de l'ancien proprietaire ne ferme pas le descripteur");

    newOwner.close();
    runner.check(!isOpenInSystem(testPipe.readEnd), "Transmission par = : le nouveau proprietaire le ferme");

    close(testPipe.writeEnd);
}

void testMoveAssignmentClosesPreviousDescriptor(TestRunner& runner) {
    TestPipe firstPipe = createTestPipe();
    TestPipe secondPipe = createTestPipe();

    FileDescriptor owner(firstPipe.readEnd);
    owner = FileDescriptor(secondPipe.readEnd);

    runner.check(!isOpenInSystem(firstPipe.readEnd),
                 "Remplacement : l'ancien descripteur du proprietaire est ferme");
    runner.check(owner.get() == secondPipe.readEnd && isOpenInSystem(secondPipe.readEnd),
                 "Remplacement : le proprietaire garde le nouveau descripteur ouvert");

    close(firstPipe.writeEnd);
    close(secondPipe.writeEnd);
}

void testNonBlocking(TestRunner& runner) {
    TestPipe testPipe = createTestPipe();
    FileDescriptor readEnd(testPipe.readEnd);
    FileDescriptor writeEnd(testPipe.writeEnd);

    runner.check(!isNonBlocking(readEnd.get()), "Non bloquant : un tuyau neuf est bloquant");

    setNonBlocking(readEnd.get());
    runner.check(isNonBlocking(readEnd.get()), "Non bloquant : setNonBlocking active l'option");
    if (!isNonBlocking(readEnd.get())) {
        return;
    }

    char buffer[16];
    ssize_t result = read(readEnd.get(), buffer, sizeof(buffer));
    bool answeredImmediately = result == -1 && (errno == EAGAIN || errno == EWOULDBLOCK);
    runner.check(answeredImmediately,
                 "Non bloquant : lire un tuyau vide repond tout de suite 'rien pour l'instant'");
}

void testNonBlockingKeepsOtherOptions(TestRunner& runner) {
    std::filesystem::path path = std::filesystem::temp_directory_path() / "ares-runtime-tests-options.txt";
    FileDescriptor file(open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644));

    setNonBlocking(file.get());
    int flags = fcntl(file.get(), F_GETFL);
    runner.check((flags & O_APPEND) != 0, "Non bloquant : les autres options du descripteur sont conservees");

    file.close();
    std::filesystem::remove(path);
}

void testCloseOnExec(TestRunner& runner) {
    TestPipe testPipe = createTestPipe();
    FileDescriptor readEnd(testPipe.readEnd);
    FileDescriptor writeEnd(testPipe.writeEnd);

    runner.check(!isCloseOnExec(readEnd.get()), "Protection : un tuyau neuf n'est pas protege");
    runner.check(childProcessSeesDescriptor(readEnd.get()),
                 "Protection : sans elle, un programme lance voit le descripteur");

    setCloseOnExec(readEnd.get());
    runner.check(isCloseOnExec(readEnd.get()), "Protection : setCloseOnExec active l'option");
    runner.check(!childProcessSeesDescriptor(readEnd.get()),
                 "Protection : avec elle, un programme lance ne voit plus le descripteur");
    runner.check(childProcessSeesDescriptor(writeEnd.get()),
                 "Protection : elle ne concerne que le descripteur choisi");
}

void testBadDescriptorIsRefused(TestRunner& runner) {
    runner.check(contains(errorWhenSettingNonBlocking(-1), "impossible de lire les options du descripteur -1"),
                 "Erreur : setNonBlocking sur un descripteur invalide");
    runner.check(contains(errorWhenSettingCloseOnExec(-1), "impossible de lire les options du descripteur -1"),
                 "Erreur : setCloseOnExec sur un descripteur invalide");
    runner.check(!isNonBlocking(-1) && !isCloseOnExec(-1),
                 "Erreur : un descripteur invalide n'a aucune option");
}

void testBrokenPipeDoesNotKillTheProgram(TestRunner& runner) {
    ignoreBrokenPipeSignal();

    TestPipe testPipe = createTestPipe();
    FileDescriptor writeEnd(testPipe.writeEnd);
    close(testPipe.readEnd);

    ssize_t result = write(writeEnd.get(), "x", 1);
    bool returnedBrokenPipeError = result == -1 && errno == EPIPE;
    runner.check(returnedBrokenPipeError,
                 "SIGPIPE ignore : ecrire dans un tuyau sans lecteur renvoie une erreur au lieu de tuer le programme");
}

void runFileDescriptorTests(TestRunner& runner) {
    testEmptyDescriptor(runner);
    testDescriptorZeroIsValid(runner);
    testClosesAutomatically(runner);
    testNeverClosesTwice(runner);
    testMoveConstructorTransfersOwnership(runner);
    testMoveAssignmentTransfersOwnership(runner);
    testMoveAssignmentClosesPreviousDescriptor(runner);
    testNonBlocking(runner);
    testNonBlockingKeepsOtherOptions(runner);
    testCloseOnExec(runner);
    testBadDescriptorIsRefused(runner);
    testBrokenPipeDoesNotKillTheProgram(runner);
}
