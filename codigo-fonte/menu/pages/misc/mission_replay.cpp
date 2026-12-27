#include "misc/mission_replay.hpp"

using namespace ol;

namespace {

constexpr int32_t doneFlag = 7;

void switchScript(const MissionPart &part, bool on) {
    const ScriptId id = scriptOf(part);
    menu::natives::missionScriptSwitch.call(id.lo, id.hi, on);
}

/* Why the game could not offer it again, or nullptr. */
const char *reasonAgainst(const MissionPart &part) {
    if (!part.isDone()) {
        return "Só uma missão já feita pode ser rejogada.";
    }
    if (part.script == 0 || part.isHeldBack() || !part.isOpen()) {
        return "O jogo está segurando esta missão.";
    }
    if (part.isOffered) {
        return "O jogo já oferece esta.";
    }
    if (isAnyMissionRunning()) {
        return "Termine a missão atual primeiro.";
    }
    return nullptr;
}

} // namespace

void MissionReplay::start(const MissionPart &part) {
    part_ = readAgain(part);
    if (const char *const reason = reasonAgainst(part_)) {
        showHelp(reason);
        return;
    }
    pending_[RecordField] = part_.record;
    pending_[UndoneField] = 0;
    hasRun_ = false;
    switchScript(part_, true);
    if (!readPart().isOffered) {
        forget();
        showHelp("O jogo não aceitou.");
        return;
    }
    menu::natives::missionFlagClear.call(part_.record, doneFlag);
    pending_[UndoneField] = readPart().isDone() ? 0 : 1;
    showHelp("O jogo oferece de novo. Vá até o início dela.");
}

void MissionReplay::putBack() {
    if (!isPending()) {
        showHelp("Nenhuma missão está sendo rejogada.");
        return;
    }
    if (readPart().isRunning) {
        showHelp("Saia da missão primeiro.");
        return;
    }
    if (!part_.isOpen()) {
        /* Another save was loaded, in which it was not reached yet. */
        forget();
        showHelp("O jogo mudou esta missão desde então. Ela fica como está.");
        return;
    }
    if (isUndone() && !part_.isDone()) {
        menu::natives::missionFlagSet.call(part_.record, doneFlag);
    }
    if (part_.isOffered) {
        switchScript(part_, false);
    }
    forget();
    showHelp("A missão está como era.");
}

/* One that was undone stays pending until it is done again, so that it can be put back. The game goes on offering it
 * then, until it is switched off. */
void MissionReplay::update() {
    constexpr uint32_t checkFrames = 30;
    if (!isPending() || frameNumber() % checkFrames != 0) {
        return;
    }
    const MissionPart &part = readPart();
    hasRun_ = hasRun_ || part.isRunning;
    if (part.isDone() && !part.isRunning && (isUndone() || !part.isOffered)) {
        if (part.isOffered) {
            switchScript(part, false);
        }
        if (hasRun_) {
            showHelp("A missão rejogada acabou.");
        }
        forget();
    }
}

void MissionReplay::writeStatus(TextWriter &out) {
    if (!isPending()) {
        out.append("none");
        return;
    }
    const MissionPart &part = readPart();
    if (part.isRunning) {
        out.append("em andamento");
    } else if (part.isWaiting) {
        out.append("espera no início dela");
    } else {
        out.append("agora não: outra hora ou personagem");
    }
}

/* The script is looked up once, also after the menu started again. */
const MissionPart &MissionReplay::readPart() {
    const bool isFound = part_.record == pending_[RecordField] && part_.script != 0;
    part_ = isFound ? readAgain(part_) : findPart(pending_[RecordField]);
    return part_;
}

void MissionReplay::forget() {
    pending_[RecordField] = 0;
    pending_[UndoneField] = 0;
    hasRun_ = false;
}
