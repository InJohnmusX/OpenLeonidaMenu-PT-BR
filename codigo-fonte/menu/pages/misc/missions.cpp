#include "misc/misc.hpp"

#include "common/map_mark.hpp"
#include "common/second_press.hpp"
#include "misc/mission_list.hpp"
#include "misc/mission_replay.hpp"
#include "teleport/teleport.hpp"

using namespace ol;

namespace {

struct StateInfo {
    const char *name = "";
    Icon icon;
    MissionState state = MissionState::Unknown;
};

/* In the order of the page. */
constexpr StateInfo states[] = {
    {.name = "Em andamento", .icon = {.texture = icons::clock, .color = 0x4da6ff}, .state = MissionState::Running},
    {.name = "Disponível", .icon = {.texture = icons::star, .color = 0xffd24d}, .state = MissionState::Available},
    {.name = "Não oferecida agora", .icon = {.texture = icons::starOutline}, .state = MissionState::Paused},
    {.name = "Feita", .icon = {.texture = icons::check, .color = 0x5fd35f}, .state = MissionState::Done},
    {.name = "Bloqueada", .icon = {.texture = icons::lock, .color = 0x9a9a9a}, .state = MissionState::Locked},
    {.name = "Desconhecida", .icon = {.texture = icons::eye, .color = 0x9a9a9a}, .state = MissionState::Unknown},
};

const char *nameOf(MissionState state) {
    for (const StateInfo &info : states) {
        if (info.state == state) {
            return info.name;
        }
    }
    return "";
}

MissionList list; /* of the group that is open */
Mission chosen;
MapMark startMark;
MissionReplay replay;

void startReplay() {
    static SecondPress press;
    if (replay.isPending()) {
        showHelp("Devolva primeiro a missão que está sendo rejogada.");
    } else if (press.confirms(
                   "Ela conta como não feita até você terminar. Faça um save seu antes e aperte de novo.")) {
        replay.start(chosen.part);
    }
}

/* On foot, because many missions start inside a building. */
class WayToStart {
  public:
    void begin(const Vec3 &start) {
        constexpr int32_t atOnce = 16;
        start_ = start;
        frames_ = 0;
        isGoing_ = true;
        const Player player = Player::current();
        if (player.vehicle()) {
            menu::natives::pedLeaveVehicle.call(player, 0, atOnce);
        }
    }

    void update() {
        constexpr int32_t mostFrames = 60; /* to get out */
        if (isGoing_ && (!Player::current().vehicle() || ++frames_ > mostFrames)) {
            isGoing_ = false;
            teleportToMark(start_);
        }
    }

    void reset() { isGoing_ = false; }

  private:
    Vec3 start_;
    int32_t frames_ = 0;
    bool isGoing_ = false;
};

WayToStart wayToStart;

void goToStart() {
    Vec3 start;
    if (findStart(chosen.part, start)) {
        wayToStart.begin(start);
    } else {
        showHelp("O jogo não tem um lugar para o início desta missão.");
    }
}

void markStart() {
    Vec3 start;
    if (findStart(chosen.part, start)) {
        startMark.show(start);
        showHelp("O início está no seu mapa.");
    } else {
        showHelp("O jogo não tem um lugar para o início desta missão.");
    }
}

void putBack() {
    static SecondPress press;
    if (!replay.isUndone() ||
        press.confirms("Isso marca como feita. Aperte de novo se este é o save em que você rejoga.")) {
        replay.putBack();
    }
}

constexpr Item missionItems[] = {
    Info("Situação", [](TextWriter &out) { out.append(nameOf(readAgain(chosen.part).state())); })
        .needs(needs<missionNeeds>),
    Info("Número na história",
         [](TextWriter &out) {
             if (chosen.number > 0) {
                 out.append(chosen.number);
             } else {
                 out.append("none");
             }
         })
        .about("O lugar dela na ordem da história"),
    Section("O início dela"),
    Action("Ir para o início", goToStart)
        .icon(icons::pin)
        .needs(needs<missionNeeds, Player::teleportNeeds, menu::natives::pedLeaveVehicle>)
        .about("Você sai do veículo antes"),
    Action("Marcar o início no mapa", markStart).needs(needs<missionNeeds, mapMarkNeeds>),
    Action("Tirar a marca", [] { startMark.hide(); }).needs(needs<mapMarkNeeds>),
    Section("Rejogar (teste)"),
    Action("Oferecer de novo", startReplay)
        .icon(icons::clock)
        .needs(needs<replayNeeds>)
        .about("Conta como não feita até você terminar; faça um save seu antes"),
};

constexpr Item replayItems[] = {
    Section("Rejogar (teste)"),
    Info("Missão rejogada", [](TextWriter &out) { replay.writeStatus(out); }).needs(needs<replayNeeds>),
    Action("Deixar como era", putBack)
        .needs(needs<replayNeeds>)
        .about("Encerra e a missão volta a contar como feita"),
};

Page missionPages[MissionList::most];
Item rows[MissionList::most + count(states)];
char headings[count(states)][32];

void openMission(const Page &page) {
    chosen = list.missions()[static_cast<int32_t>(&page - missionPages)];
}

/* One heading for each state, with its missions below it. */
List<const Item> writeRows() {
    const List<const Mission> missions = list.missions();
    int32_t used = 0;
    for (int32_t i = 0; i < count(states); i++) {
        const int32_t heading = used++;
        for (int32_t mission = 0; mission < missions.size(); mission++) {
            if (missions[mission].part.state() == states[i].state) {
                Page &page = missionPages[mission];
                page = {.title = missions[mission].title, .items = missionItems, .opened = openMission};
                rows[used++] = Submenu(page.title, page).icon(states[i].icon.texture, states[i].icon.color);
            }
        }
        const int32_t size = used - heading - 1;
        if (size == 0) {
            used--;
            continue;
        }
        TextWriter(headings[i]).append(states[i].name, " (", size, ")");
        rows[heading] = Section(headings[i]);
    }
    return {rows, used};
}

constexpr Item nothing[] = {Info("Nada", [](TextWriter &out) { out.append("conhecido pelo jogo"); })};

struct Group {
    const char *name;
    MissionKind kind;
    uint32_t icon;
};

constexpr Group groups[] = {
    {.name = "História", .kind = MissionKind::Story, .icon = icons::star},
    {.name = "Contatos e estranhos", .kind = MissionKind::Contacts, .icon = icons::people},
    {.name = "Corridas e desafios", .kind = MissionKind::Races, .icon = icons::raceFlag},
    {.name = "Atividades", .kind = MissionKind::Activities, .icon = icons::golf},
};

Page groupPages[count(groups)];
Item groupItems[count(groups) + count(replayItems)];

void openGroup(const Page &page) {
    const auto index = static_cast<int32_t>(&page - groupPages);
    list.read(groups[index].kind);
    const List<const Item> items = writeRows();
    groupPages[index].items = items.size() > 0 ? items : List<const Item>(nothing);
}

void openGroups(const Page & /*page*/) {
    for (int32_t i = 0; i < count(groups); i++) {
        const Group &group = groups[i];
        groupPages[i] = {.title = group.name, .items = nothing, .opened = openGroup};
        groupItems[i] = Submenu(group.name, groupPages[i]).icon(group.icon).needs(needs<missionNeeds>);
    }
    for (int32_t i = 0; i < count(replayItems); i++) {
        groupItems[count(groups) + i] = replayItems[i];
    }
}

constexpr Setting settings[] = {
    {"mission_replay", replay.saved()},
};

void frame() {
    wayToStart.update();
    if (areKnown(needs<replayNeeds>)) {
        replay.update();
    }
}

} // namespace

const Feature missionsFeature = {.settings = settings, .init = [] { wayToStart.reset(); }, .frame = frame};

const Page missionsPage = {.title = "Missões", .items = groupItems, .opened = openGroups};
