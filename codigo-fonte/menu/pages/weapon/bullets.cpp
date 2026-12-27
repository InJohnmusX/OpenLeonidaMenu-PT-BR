#include "weapon/weapon.hpp"

#include "common/bullet.hpp"
#include "common/fight.hpp"
#include "weapon/carried.hpp"
#include "weapon/flamethrower.hpp"
#include "weapon/quiet_explosions.hpp"
#include "weapon/special_bullets.hpp"

using namespace ol;

namespace {

constexpr float reach = 300.0F; /* metres */

int32_t explosive; /* 0 is off */
int32_t size;
bool oneShot;
bool fire;
bool pushing;
bool rapid;

float blastSize() {
    return static_cast<float>(size + 1);
}

/* A blast right in front of the player would kill them. */
bool isFar(const Vec3 &position) {
    constexpr float leastDistance = 7.0F;
    return Player::current().distanceTo(position) > leastDistance * blastSize();
}

/* More bullets than the gun shoots by itself. */
void shootRapidly() {
    constexpr uint32_t framesBetween = 3;
    constexpr int32_t damage = 40;
    const Input &input = padInput();
    const Player player = Player::current();
    if (frameNumber() % framesBetween != 0 || !input.isHeld(buttons::r2) || !input.isHeld(buttons::l2) ||
        player.vehicle()) {
        return;
    }
    RayEnd end;
    const Weapon weapon = player.inventory().currentWeapon();
    if (isGun(weapon) && cameraRay(reach, end)) {
        fireBullet(muzzle(), end.position, weapon, damage);
    }
}

void hitEntity(const Entity &entity) {
    constexpr float pushSpeed = 25.0F;
    if (pushing) {
        entity.push(cameraForward(), pushSpeed);
    }
    if (oneShot) {
        killEntity(entity);
    }
}

void frame() {
    if (rapid) {
        shootRapidly();
    }
    const bool isOn = explosive != 0 || oneShot || fire || pushing;
    RayEnd end;
    if (!isOn || !isPlayerShooting() || !cameraRay(reach, end) || !end.hit) {
        return;
    }
    if (isFar(end.position)) {
        if (explosive != 0) {
            explodeAt(end.position, chosenExplosion(explosive), blastSize());
        }
        if (fire) {
            explodeAt(end.position, ExplosionKind::Molotov, 1.0F);
        }
    }
    if (end.entity) {
        hitEntity(end.entity);
    }
}

constexpr const char *sizeNames[] = {"x1", "x2", "x3", nullptr};

const Setting settings[] = {
    {"explosive_bullets", explosive, explosionNames, 0},
    {"explosion_size", size, sizeNames, 0},
    {"one_shot_kill", oneShot, false},
    {"rapid_fire", rapid, false},
    {"fire_ammo", fire, false},
    {"push_bullets", pushing, false},
};

constexpr Item items[] = {
    Choice("Balas explosivas", explosive, explosionNames)
        .needs(needs<shotNeeds, natives::pedExplosion>)
        .about("Seus tiros explodem onde acertam, mas não perto de você"),
    Choice("Tamanho da explosão", size, sizeNames).withoutPosition(),
    Toggle("Matar com um tiro", oneShot)
        .needs(needs<shotNeeds, natives::entitySetHealth, natives::vehicleExplode>)
        .about("Pessoas que você acerta morrem, e veículos explodem"),
    Toggle("Tiro rápido (segure R2)", rapid)
        .needs(needs<cameraRayNeeds, bulletNeeds>)
        .about("Mire com L2 e segure R2 para atirar muito mais balas"),
    Toggle("Balas de fogo (onde acerta queima)", fire)
        .needs(needs<shotNeeds, natives::pedExplosion>)
        .about("Começa um fogo onde acerta, mas não perto de você"),
    Toggle("Balas de campo de força", pushing)
        .needs(needs<shotNeeds, natives::entitySetVelocity>)
        .about("O que você acerta é jogado para longe"),
    Section("Especial"),
    Choice("Tipo de bala", bulletType, bulletTypeNames)
        .needs(needs<shotNeeds, specialBulletNeeds>)
        .about("Sua arma também dispara foguete ou bala de choque; foguetes não a menos de 10 m"),
    Toggle("Foguetes guiados", guidedRockets)
        .needs(needs<guidedRocketNeeds>)
        .about("Vire a câmera para guiar seus foguetes enquanto voam"),
    Toggle("Lança-chamas (segure R2)", flamethrower)
        .needs(needs<flamethrowerNeeds>)
        .about("Sai fogo das suas mãos, até 12 m; também sem arma, só a pé"),
    Section("Explosões"),
    Toggle("Sem efeitos de explosão", noExplosionEffects)
        .needs(needs<explosionNeeds>)
        .about("As explosões não mostram fogo nem fumaça, mas ainda dão dano"),
    Toggle("Sem tremor de câmera em explosões", noExplosionShake).needs(needs<explosionNeeds>),
};

} // namespace

const Feature bulletsFeature = {.settings = settings, .frame = frame};

const Page bulletsPage = {.title = "Balas", .items = items};
