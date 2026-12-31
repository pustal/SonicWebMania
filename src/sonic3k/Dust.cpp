// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

namespace s3k {

ObjectDust *Dust = nullptr;

namespace {
void Dust_Update(void) {}
void Dust_LateUpdate(void) {}
void Dust_StaticUpdate(void) {}
void Dust_Draw(void) {}
void Dust_Create(void *) {}
} // namespace

void Dust_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Dust), "Dust", sizeof(EntityDust), sizeof(ObjectDust), Dust_Update,
                        Dust_LateUpdate, Dust_StaticUpdate, Dust_Draw, Dust_Create, nullptr, nullptr, nullptr, nullptr, nullptr);
}

} // namespace s3k
