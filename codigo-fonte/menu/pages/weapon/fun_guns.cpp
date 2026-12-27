#include "weapon/weapon.hpp"

#include "weapon/no_limits.hpp"

using namespace ol;

namespace {

bool teleportGun;
bool gravityGun;
bool canPull;
int32_t launchPower;
int32_t grabReach;

void teleport() {
    constexpr float reach = 300.0F; /* metres */
    constexpr Vec3 above = {.z = 1.0F};
    RayEnd end;
    if (isPlayerShooting() && !Player::isTeleporting() && cameraRay(reach, end) && end.hit) {
        Player::teleport(end.position + above);
    }
}

/* Holds something in front of the player, and throws it. */
class GravityGun {
  public:
    [[nodiscard]] bool isHolding() const { return static_cast<bool>(grabbed_.handle()); }

    void update() {
        if (!gravityGun || !padInput().isHeld(buttons::r2)) {
            letGo();
        } else if (grabbed_) {
            hold();
        } else {
            grab();
        }
    }

  private:
    static constexpr float firstDistance = 8.0F; /* metres */
    static constexpr float leastDistance = 4.0F;

    void grab() {
        RayEnd end;
        if (!Player::current().vehicle() && cameraRay(static_cast<float>(grabReach), end) && end.entity) {
            grabbed_ = end.entity;
            distance_ = firstDistance;
        }
    }

    void hold() {
        constexpr float pullSpeed = 12.0F;  /* metres per second */
        constexpr float followSpeed = 6.0F; /* for each metre it is off */
        const float step = pullSpeed * frameSeconds();
        if (canPull && padInput().isHeld(buttons::l1)) {
            distance_ = distance_ > leastDistance ? distance_ - step : leastDistance;
        } else if (canPull && padInput().isHeld(buttons::r1)) {
            distance_ += step;
        }
        const Vec3 place = cameraPosition() + (cameraForward() * distance_);
        grabbed_.setVelocity((place - grabbed_.position()) * followSpeed);
    }

    void letGo() {
        constexpr float speedStep = 5.0F;
        if (grabbed_) {
            grabbed_.push(cameraForward(), static_cast<float>(launchPower) * speedStep);
        }
        grabbed_ = {};
    }

    Entity grabbed_;
    float distance_ = 0.0F;
};

GravityGun gun;

void frame() {
    if (teleportGun) {
        teleport();
    }
    if (gravityGun || gun.isHolding()) {
        gun.update();
    }
}

constexpr IntRange powerRange = {.min = 1, .max = 20, .step = 1, .initial = 6};
constexpr IntRange reachRange = {.min = 20, .max = 300, .step = 10, .initial = 100};

constexpr Setting settings[] = {
    {"teleport_gun", teleportGun, false},  {"gravity_gun", gravityGun, false},
    {"gravity_gun_pull", canPull, true},   {"launch_power", launchPower, powerRange},
    {"grab_reach", grabReach, reachRange},
};

constexpr const OffsetId *punchNeeds =
    needs<menu::natives::pedCanRagdoll, nearbyNeeds, menu::natives::pedMeleeTarget, natives::entitySetVelocity>;

constexpr Item items[] = {
    Toggle("Arma de teleporte", teleportGun)
        .needs(needs<shotNeeds, Player::teleportNeeds>)
        .about("Leva você ao lugar em que atirar"),
    Toggle("Atirar veículos", shootVehicles)
        .needs(needs<shotNeeds, vehicleNeeds>)
        .about("Todo tiro também joga um carro aleatório"),
    Toggle("Arma de gravidade (segure R2)", gravityGun)
        .needs(needs<cameraRayNeeds, natives::entitySetVelocity, addresses::entityObject>)
        .about("Ergue o que você olha; solte R2 para jogar; só a pé"),
    Choice("Atirar pessoas", shootPeople, shootPeopleNames)
        .needs(needs<shotNeeds, personNeeds>)
        .about("Todo tiro também joga uma pessoa ou um animal"),
    Section("Sem limites"),
    Toggle("Atirar em qualquer lugar (até proibidos)", shootAnywhere)
        .needs(needs<shootAnywhereNeeds>)
        .about("Deixa usar armas onde o jogo proíbe"),
    Toggle("Ferir pessoas e veículos protegidos", hurtProtected)
        .needs(needs<hurtProtectedNeeds>)
        .about("Deixa ferir quem o jogo protege; mire neles primeiro"),
    Section("Arma de gravidade"),
    Number("Força do lançamento", launchPower, powerRange).about("Com que força a arma de gravidade joga"),
    Number("Alcance para pegar (m)", grabReach, reachRange).about("A que distância a arma de gravidade pega algo"),
    Toggle("Puxar / afastar (L1 / R1)", canPull).about("Aproxima ou afasta o que você segura com a arma de gravidade"),
    Section("Corpo a corpo"),
    Toggle("Supersoco", superPunch).needs(punchNeeds).about("Seus socos jogam pessoas e veículos longe"),
    Number("Força do soco", punchPower, punchRange).about("A que distância Supersoco e Soco explosivo jogam"),
    Toggle("Soco explosivo", explosivePunch).needs(punchNeeds).about("O que você soca voa longe e depois explode"),
    Toggle("Matar com um golpe (corpo a corpo)", deadlyPunch).needs(punchNeeds).about("Quem você acerta em uma briga morre"),
};

} // namespace

const Feature funGunsFeature = {.settings = settings, .frame = frame};

const Page funGunsPage = {.title = "Armas divertidas", .items = items};
