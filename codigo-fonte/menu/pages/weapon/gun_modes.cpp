#include "weapon/weapon.hpp"

#include "common/bullet.hpp"
#include "common/slow_motion.hpp"
#include "misc/misc.hpp"
#include "weapon/carried.hpp"
#include "weapon/shot_mode.hpp"

using namespace ol;

namespace {

constexpr int32_t damage = 100;

bool airstrike;
bool tenfold;
int32_t mode;
int32_t slowAim;
bool invisible;
bool triggerbot;
bool laser;
int32_t laserColor;
int32_t impact;
bool firework;

ShotMode chosenMode() {
    return static_cast<ShotMode>(mode);
}

/* --- Bullets --------------------------------------------------------------------------------- */

Weapon heldWeapon() {
    return Player::current().inventory().currentWeapon();
}

/* More bullets, a little off to every side. */
void fireMore(const Vec3 &target) {
    constexpr int32_t more = 9;
    constexpr float spread = 0.03F;
    const Weapon weapon = heldWeapon();
    if (!isGun(weapon)) {
        return;
    }
    const Vec3 from = muzzle();
    const float off = from.distance(target) * spread;
    for (int32_t i = 0; i < more; i++) {
        const Vec3 aside = {
            .x = randomBetween(-off, off),
            .y = randomBetween(-off, off),
            .z = randomBetween(-off, off),
        };
        fireBullet(from, target + aside, weapon, damage);
    }
}

/* Some blasts around a place, one after the other. */
class Airstrike {
  public:
    void call(const Vec3 &place) {
        constexpr float leastDistance = 10.0F; /* metres */
        constexpr uint32_t frames = 60;
        if (Player::current().distanceTo(place) > leastDistance) {
            place_ = place;
            framesLeft_ = frames;
        }
    }

    void update() {
        constexpr uint32_t blasts = 4;
        constexpr uint32_t framesBetween = 8;
        constexpr float radius = 4.0F;
        if (framesLeft_ == 0) {
            return;
        }
        framesLeft_--;
        if (framesLeft_ < blasts * framesBetween && framesLeft_ % framesBetween == 0) {
            explodeAt(randomAround(place_, 0.0F, radius), ExplosionKind::Rocket, 1.0F);
        }
    }

  private:
    Vec3 place_;
    uint32_t framesLeft_ = 0;
};

Airstrike strike;

/* --- Aiming ---------------------------------------------------------------------------------- */

constexpr const char *slowNames[] = {"Desligado", "Ao mirar", "Ao atirar", nullptr};
constexpr int32_t whileAiming = 1;
constexpr int32_t whileShooting = 2;

struct LightColor {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

constexpr const char *laserNames[] = {"Vermelho", "Verde", "Azul", "Branco", "Amarelo", "Rosa", "Ciano", "Laranja", nullptr};
constexpr LightColor laserColors[] = {
    {.red = 255, .green = 0, .blue = 0},   {.red = 0, .green = 255, .blue = 0},
    {.red = 0, .green = 60, .blue = 255},  {.red = 255, .green = 255, .blue = 255},
    {.red = 255, .green = 230, .blue = 0}, {.red = 255, .green = 60, .blue = 200},
    {.red = 0, .green = 255, .blue = 255}, {.red = 255, .green = 120, .blue = 0},
};
static_assert(count(laserNames) == count(laserColors) + 1, "one name for each color");

void shineLaser(const Vec3 &place) {
    constexpr float before = 0.1F; /* the surface, in metres */
    constexpr float radius = 0.35F;
    constexpr float strength = 60.0F;
    const LightColor &color = laserColors[laserColor];
    menu::natives::light.call(place - (cameraForward() * before), color.red, color.green, color.blue, radius, strength);
}

/* Shoots by itself when the player aims at somebody. */
void pullTrigger(const RayEnd &end) {
    constexpr uint32_t framesBetween = 8;
    static uint32_t last;
    const Weapon weapon = heldWeapon();
    if (frameNumber() - last >= framesBetween && end.entity.asPerson().isAlive() && isGun(weapon)) {
        fireBullet(muzzle(), end.position, weapon, damage);
        last = frameNumber();
    }
}

void whileAimingAt(const RayEnd &end) {
    if (laser && end.hit) {
        shineLaser(end.position);
    }
    if (triggerbot) {
        pullTrigger(end);
    }
    if (chosenMode() == ShotMode::Magnet && end.hit) {
        useMagnet(end.position);
    }
}

/* --- Effects --------------------------------------------------------------------------------- */

/* The names begin with "Off". */
constexpr const char *impactNames[] = {
    "Desligado",         "Fogo de artifício", "Granada de luz", "Explosão de RPG", "Faíscas", "Elétrico", "Brasas",
    "Jato de sangue", "Vidro",    "Poeira",      "Areia",      "Água",  nullptr,
};
constexpr Particle impacts[] = {
    Particle::named("exp_grd_firework", "exp_core"),
    Particle::named("exp_grd_flashbang", "exp_core"),
    Particle::named("exp_air_rpg", "exp_core"),
    Particle::named("ent_sht_sparks", "ent_core"),
    Particle::named("ent_sht_electric_sparks", "ent_core"),
    Particle::named("weap_bul_entry_embers", "weap_core"),
    Particle::named("blood_explosion", "core"),
    Particle::named("glass_smash", "code_core"),
    Particle::named("col_bang_generic_dust", "core"),
    Particle::named("col_bang_sand", "core"),
    Particle::named("water_splash_obj_in", "code_core"),
};
static_assert(count(impactNames) == count(impacts) + 2, "one name for each effect");
constexpr const Particle &fireworkEffect = impacts[0];

void showFirework() {
    constexpr uint32_t rightHand = 0xb35aba83;
    constexpr float scale = 0.3F;
    if (loadParticles(fireworkEffect.file)) {
        burstParticle(fireworkEffect, Player::current(), rightHand, scale);
    }
}

void showImpact(const Vec3 &place) {
    const Particle &effect = impacts[impact - 1];
    if (loadParticles(effect.file)) {
        burstParticleAt(effect, place, 1.0F);
    }
}

/* --- Every frame ----------------------------------------------------------------------------- */

void onShot(const RayEnd &end) {
    if (firework) {
        showFirework();
    }
    if (!end.hit) {
        return;
    }
    if (impact != 0) {
        showImpact(end.position);
    }
    if (tenfold) {
        fireMore(end.position);
    }
    if (airstrike) {
        strike.call(end.position);
    }
    useShotMode(chosenMode(), end);
}

EntitySwitch invisibleWeapon(invisible, [](const Entity &player, bool on) {
    menu::natives::pedWeaponVisible.call(player, !on, 0, 0, 0);
});

void frame() {
    constexpr float reach = 250.0F; /* metres */
    const Player player = Player::current();
    const Input &input = padInput();
    const bool isAiming = input.isHeld(buttons::l2) && !player.vehicle();
    invisibleWeapon.update(player);
    strike.update();
    updateGrapple();
    if (isAiming && (slowAim == whileAiming || (slowAim == whileShooting && input.isHeld(buttons::r2)))) {
        slowMotion::useNow();
    }
    const bool isAnyOn =
        airstrike || tenfold || chosenMode() != ShotMode::Off || impact != 0 || firework || laser || triggerbot;
    const bool hasShot = isAnyOn && isPlayerShooting();
    RayEnd end;
    if (!isAnyOn || (!isAiming && !hasShot) || !cameraRay(reach, end)) {
        return;
    }
    if (isAiming) {
        whileAimingAt(end);
    }
    if (hasShot) {
        onShot(end);
    }
}

const Setting settings[] = {
    {"airstrike_gun", airstrike, false},
    {"tenfold_bullets", tenfold, false},
    {"gun_mode", mode, shotModeNames, 0},
    {"magnet_gun_pulls", magnetTarget, magnetTargetNames, 0},
    {"slow_aim", slowAim, slowNames, 0},
    {"aim_night_vision", aimNightVision, false},
    {"invisible_weapon", invisible, false},
    {"triggerbot", triggerbot, false},
    {"aim_snap", aimSnap, false},
    {"laser", laser, false},
    {"laser_color", laserColor, laserNames, 0},
    {"impact_fx", impact, impactNames, 0},
    {"firework_muzzle", firework, false},
};

constexpr Item items[] = {
    Section("Balas"),
    Toggle("Arma de ataque aéreo (tiro a > 10 m)", airstrike)
        .needs(needs<shotNeeds, natives::pedExplosion>)
        .about("Quatro foguetes caem no lugar em que você atira"),
    Toggle("Balas em dobro de dez", tenfold)
        .needs(needs<shotNeeds, bulletNeeds>)
        .about("Cada tiro dispara mais nove balas ao redor"),
    Section("Modos de arma"),
    Choice("Modo da arma", mode, shotModeNames)
        .needs(needs<shotNeeds, Entity::moveNeeds, addresses::entityObject>)
        .about("O que seus tiros fazem; Ímã já funciona enquanto você mira com L2"),
    Choice("Ímã puxa", magnetTarget, magnetTargetNames)
        .about("O que vem de até 60 m para o lugar em que você mira com L2"),
    Section("Mira"),
    Choice("Mira em câmera lenta", slowAim, slowNames)
        .needs(needs<menu::natives::timeScale>)
        .about("Deixa o jogo lento ao mirar com L2, ou só enquanto também atira"),
    Toggle("Visão noturna ao mirar (L2)", aimNightVision).needs(needs<effectNeeds>),
    Toggle("Arma invisível", invisible)
        .needs(needs<menu::natives::pedWeaponVisible>)
        .about("Só o visual: ela ainda atira"),
    Toggle("Gatilho automático (mira)", triggerbot)
        .needs(needs<cameraRayNeeds, bulletNeeds>)
        .about("Atira sozinha quando você mira em alguém com L2"),
    Toggle("Puxão da mira", aimSnap)
        .needs(needs<aimbotNeeds>)
        .about("Vira a câmera para o alvo mais próximo por um instante ao apertar L2"),
    Toggle("Mira laser (L2)", laser)
        .needs(needs<cameraRayNeeds, menu::natives::light>)
        .about("Uma luzinha no lugar em que você mira"),
    Choice("Cor do laser", laserColor, laserNames),
    Section("Efeitos"),
    Choice("Efeito do impacto", impact, impactNames)
        .needs(needs<shotNeeds, particleNeeds, natives::particleStartAt>)
        .about("Um efeito onde seus tiros acertam; não dá dano"),
    Toggle("Fogos no cano", firework)
        .needs(needs<shotNeeds, particleNeeds>)
        .about("Fogos de artifício na sua mão a cada tiro"),
};

} // namespace

const Feature gunModesFeature = {.settings = settings, .frame = frame};

const Page gunModesPage = {.title = "Modos de arma e mira", .items = items};
