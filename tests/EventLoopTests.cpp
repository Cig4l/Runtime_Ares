#include "tests/EventLoopTests.hpp"

#include "adapter/outbounds/MemoryLogger.hpp"
#include "infra/EventLoop.hpp"
#include "infra/FileDescriptor.hpp"
#include "tests/TestPipe.hpp"

#include <chrono>
#include <csignal>
#include <ctime>
#include <stdexcept>
#include <string>
#include <unistd.h>

std::string readFromPipe(int descriptor) {
    char buffer[100];
    ssize_t byteCount = read(descriptor, buffer, sizeof(buffer));
    if (byteCount <= 0) {
        return "";
    }
    return std::string(buffer, byteCount);
}

void writeToPipe(int descriptor, const std::string& text) {
    ssize_t byteCount = write(descriptor, text.data(), text.size());
    if (byteCount == -1) {
        throw std::runtime_error("impossible d'ecrire dans le tuyau de test");
    }
}

long long millisecondsSince(std::chrono::steady_clock::time_point start) {
    std::chrono::steady_clock::duration elapsed = std::chrono::steady_clock::now() - start;
    return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
}

void doNothing() {
}

void doNothingOnSignal(int) {
}

void testReadableDescriptor(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe activePipe = createTestPipe();
    TestPipe silentPipe = createTestPipe();
    FileDescriptor activeRead(activePipe.readEnd);
    FileDescriptor activeWrite(activePipe.writeEnd);
    FileDescriptor silentRead(silentPipe.readEnd);
    FileDescriptor silentWrite(silentPipe.writeEnd);
    std::string received;
    bool silentWasCalled = false;

    loop.watch(silentRead.get(), [&]() { silentWasCalled = true; });
    loop.watch(activeRead.get(), [&]() { received += readFromPipe(activeRead.get()); });
    loop.startTimer(10, [&]() { writeToPipe(activeWrite.get(), "un"); });
    loop.startTimer(20, [&]() { writeToPipe(activeWrite.get(), "deux"); });
    loop.startTimer(40, [&]() { loop.stop(); });
    loop.run();

    runner.check(received == "undeux", "Boucle : la fonction est appelee a chaque arrivee de donnees");
    runner.check(!silentWasCalled, "Boucle : un tuyau silencieux n'est pas appele et ne bloque pas les autres");
}

void testClosedWriterIsReported(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe testPipe = createTestPipe();
    FileDescriptor readEnd(testPipe.readEnd);
    close(testPipe.writeEnd);
    int callCount = 0;

    loop.watch(readEnd.get(), [&]() {
        callCount++;
        loop.unwatch(readEnd.get());
    });
    loop.startTimer(20, doNothing);
    loop.run();

    runner.check(callCount == 1, "Boucle : la disparition de celui qui ecrit appelle aussi la fonction");
}

void testUnwatchDuringCallback(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe firstPipe = createTestPipe();
    TestPipe secondPipe = createTestPipe();
    FileDescriptor firstRead(firstPipe.readEnd);
    FileDescriptor firstWrite(firstPipe.writeEnd);
    FileDescriptor secondRead(secondPipe.readEnd);
    FileDescriptor secondWrite(secondPipe.writeEnd);
    writeToPipe(firstWrite.get(), "x");
    writeToPipe(secondWrite.get(), "x");
    int callCount = 0;

    Callback unwatchBoth = [&]() {
        loop.unwatch(firstRead.get());
        loop.unwatch(secondRead.get());
        callCount++;
    };
    loop.watch(firstRead.get(), unwatchBoth);
    loop.watch(secondRead.get(), unwatchBoth);
    loop.run();

    runner.check(callCount == 1, "Boucle : un tuyau retire par un autre au meme moment n'est plus appele");
}

void testClosedDescriptorIsRemoved(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe testPipe = createTestPipe();
    close(testPipe.readEnd);
    close(testPipe.writeEnd);
    bool wasCalled = false;

    loop.watch(testPipe.readEnd, [&]() { wasCalled = true; });
    loop.startTimer(20, doNothing);
    loop.run();

    runner.check(!wasCalled, "Boucle : un descripteur deja ferme n'est pas appele");
    runner.check(logger.entries().size() == 1 && logger.entries()[0].level == LogLevel::Error &&
                 contains(logger.entries()[0].message, "ferme alors qu'il etait encore surveille"),
                 "Boucle : un descripteur deja ferme est signale une seule fois dans le journal");
}

void testTimerDelay(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    long long elapsedMs = 0;
    int callCount = 0;

    loop.startTimer(50, [&]() {
        elapsedMs = millisecondsSince(start);
        callCount++;
    });
    loop.startTimer(150, doNothing);
    loop.run();

    runner.check(elapsedMs >= 50 && elapsedMs < 140, "Minuteur : il se declenche apres son delai, sans trop de retard");
    runner.check(callCount == 1, "Minuteur : il ne se declenche qu'une fois");
}

void testTimersOrder(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    std::string order;

    loop.startTimer(3, [&]() { order += "C"; });
    loop.startTimer(1, [&]() { order += "A"; });
    loop.startTimer(2, [&]() { order += "B"; });
    usleep(10000);
    loop.run();

    runner.check(order == "ABC", "Minuteur : meme en retard, ils se declenchent dans l'ordre de leur echeance");
}

void testCancelTimer(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    bool firstWasCalled = false;
    bool secondWasCalled = false;

    int firstTimer = loop.startTimer(5, [&]() { firstWasCalled = true; });
    loop.cancelTimer(firstTimer);

    int secondTimer = loop.startTimer(2, [&]() { secondWasCalled = true; });
    loop.startTimer(1, [&]() { loop.cancelTimer(secondTimer); });
    usleep(10000);
    loop.run();

    runner.check(!firstWasCalled, "Minuteur : annule avant le depart, il ne se declenche pas");
    runner.check(!secondWasCalled, "Minuteur : annule par un autre au meme moment, il ne se declenche pas");
}

void testTimerStartedByTimer(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    std::string order;

    loop.startTimer(5, [&]() {
        order += "A";
        loop.startTimer(5, [&]() { order += "B"; });
    });
    loop.run();

    runner.check(order == "AB", "Minuteur : un minuteur peut en lancer un autre");
}

void testDataComesBeforeTimers(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe testPipe = createTestPipe();
    FileDescriptor readEnd(testPipe.readEnd);
    FileDescriptor writeEnd(testPipe.writeEnd);
    writeToPipe(writeEnd.get(), "x");
    std::string order;

    loop.watch(readEnd.get(), [&]() {
        order += "donnees ";
        loop.unwatch(readEnd.get());
    });
    loop.startTimer(0, [&]() { order += "minuteur"; });
    loop.run();

    runner.check(order == "donnees minuteur",
                 "Boucle : une reponse deja arrivee est lue avant de declencher un delai depasse");
}

void testStop(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe firstPipe = createTestPipe();
    TestPipe secondPipe = createTestPipe();
    FileDescriptor firstRead(firstPipe.readEnd);
    FileDescriptor firstWrite(firstPipe.writeEnd);
    FileDescriptor secondRead(secondPipe.readEnd);
    FileDescriptor secondWrite(secondPipe.writeEnd);
    writeToPipe(firstWrite.get(), "x");
    writeToPipe(secondWrite.get(), "x");
    int callCount = 0;
    bool timerWasCalled = false;

    Callback stopLoop = [&]() {
        callCount++;
        loop.stop();
    };
    loop.watch(firstRead.get(), stopLoop);
    loop.watch(secondRead.get(), stopLoop);
    loop.startTimer(0, [&]() { timerWasCalled = true; });
    loop.run();

    runner.check(callCount == 1 && !timerWasCalled, "Arret : apres stop(), plus rien n'est appele");

    loop.run();
    runner.check(callCount == 2, "Arret : la boucle peut etre relancee ensuite");
}

void testNothingToWaitFor(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    loop.run();

    runner.check(true, "Arret : sans rien a surveiller, la boucle se termine au lieu d'attendre indefiniment");
}

void testWaitingDoesNotUseTheProcessor(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe testPipe = createTestPipe();
    FileDescriptor readEnd(testPipe.readEnd);
    FileDescriptor writeEnd(testPipe.writeEnd);

    loop.watch(readEnd.get(), doNothing);
    loop.startTimer(200, [&]() { loop.stop(); });
    std::clock_t processorTimeBefore = std::clock();
    loop.run();
    double usedSeconds = static_cast<double>(std::clock() - processorTimeBefore) / CLOCKS_PER_SEC;

    runner.check(usedSeconds < 0.05, "Boucle : attendre ne consomme presque pas de processeur");
}

void testSignalDoesNotBreakTheLoop(TestRunner& runner) {
    MemoryLogger logger;
    EventLoop loop(logger);
    TestPipe testPipe = createTestPipe();
    FileDescriptor readEnd(testPipe.readEnd);
    FileDescriptor writeEnd(testPipe.writeEnd);
    bool wasCalled = false;
    bool timerWasCalled = false;

    std::signal(SIGALRM, doNothingOnSignal);
    ualarm(10000, 0);
    loop.watch(readEnd.get(), [&]() { wasCalled = true; });
    loop.startTimer(40, [&]() {
        timerWasCalled = true;
        loop.stop();
    });
    loop.run();
    std::signal(SIGALRM, SIG_DFL);

    runner.check(timerWasCalled && !wasCalled, "Boucle : un signal recu pendant l'attente ne la perturbe pas");
}

void runEventLoopTests(TestRunner& runner) {
    testReadableDescriptor(runner);
    testClosedWriterIsReported(runner);
    testUnwatchDuringCallback(runner);
    testClosedDescriptorIsRemoved(runner);
    testTimerDelay(runner);
    testTimersOrder(runner);
    testCancelTimer(runner);
    testTimerStartedByTimer(runner);
    testDataComesBeforeTimers(runner);
    testStop(runner);
    testNothingToWaitFor(runner);
    testWaitingDoesNotUseTheProcessor(runner);
    testSignalDoesNotBreakTheLoop(runner);
}
