#pragma once
// Engine addresses and object layouts for FalloutNV.exe 1.4.0.525.
// Each value has a tag that shows its source:
//   JIP   = JIP LN NVSE source
//   ST    = Stewie Tweaks 10.00 source
//   SO    = ShowOff NVSE source
//   ID    = Involuntary Discharge NVSE source
//   EXE   = verified in the disassembly of FalloutNV_1.4.0.525_unpacked.exe
// Reference sources are in "Acoustics/reference", the unpacked executable in "Acoustics/engine/bin".

#include <cstdint>

namespace sdg::engine {

	// Globals
	constexpr std::uintptr_t kPlayerSingleton = 0x11DEA3C;  // PlayerCharacter* (JIP)
	constexpr std::uintptr_t kTimeGlobal = 0x11F6394;  // TimeGlobal (JIP)
	constexpr std::uintptr_t kTimer_SecondsPassed = 0x0C;  // float, game seconds of the last frame (JIP)

	// Functions
	constexpr std::uintptr_t kLookupFormByID = 0x4839C0;  // TESForm* __cdecl(UInt32 formID) (ST, SO)
	constexpr std::uintptr_t kRefr_Get3D = 0x43FCD0;  // NiNode* __thiscall() (ID; EXE)
	constexpr std::uintptr_t kActor_IsWeaponOut = 0x8A16D0;  // bool __thiscall(), process vtbl +0x454 (ST; EXE)

	// void __thiscall TESObjectWEAP::Fire(TESObjectREFR* source). Fires one shot with sound and a projectile per pellet. (JIP; EXE: ret 4)
	constexpr std::uintptr_t kWeapon_Fire = 0x523150;

	// Projectile* __cdecl Projectile::Spawn, 16 arguments (0x40 bytes). (ST BulletTrails; EXE)
	constexpr std::uintptr_t kProjectile_Spawn = 0x9BCA60;

	// Call to Projectile::Spawn in TESObjectWEAP::Fire, inside the loop over pellets. Stewie Tweaks Bullet Trails also redirects it. (ST; EXE)
	constexpr std::uintptr_t kFire_SpawnProjectileCall = 0x5245BD;

	// Muzzle Flash

	// void __cdecl(TESObjectREFR* source, Projectile* projectile). Turns on the muzzle flash of a source for a projectile. (EXE: call at 0x9C30C1)
	constexpr std::uintptr_t kShowMuzzleFlash = 0x9BB6D0;

	// void __thiscall MuzzleFlash::Update(float secondsPassed, TESObjectREFR* source). (EXE: ret 8, call at 0x887C53)
	constexpr std::uintptr_t kMuzzleFlash_Update = 0x9BB080;

	constexpr std::uintptr_t kMuzzleFlash_Enabled = 0x00;  // UInt8 (JIP; EXE)
	constexpr std::uintptr_t kMuzzleFlash_Clock = 0x04;  // float, counted down by every update (EXE 0x9BB1D3)

	// Death Drop (docs "00 Plan.md")

	// void __thiscall Actor::TryDropWeapon(). Drops the equipped weapon at the weapon node and fires OnDrop. (SO; EXE: ret)
	constexpr std::uintptr_t kActor_TryDropWeapon = 0x89F580;

	// Call to Actor::TryDropWeapon in Actor::Kill (0x89D900). (EXE)
	constexpr std::uintptr_t kKill_TryDropWeaponCall = 0x89F1FC;

	// Call to Actor::IsWeaponOut in Actor::TryDropWeapon. Stewie Tweaks also redirects it. (ST; EXE)
	constexpr std::uintptr_t kTryDrop_IsWeaponOutCall = 0x89F606;

	// Call in Actor::TryDropWeapon that adds the dropped reference to the dropped items of the actor. Involuntary Discharge also redirects it. (ID; EXE)
	constexpr std::uintptr_t kTryDrop_AddDroppedItemCall = 0x89F71C;

	// void __cdecl(Actor*, TESObjectREFR* droppedRef). (ID; EXE: 0x56ACB0)
	constexpr std::uintptr_t kActor_AddDroppedItem = 0x56ACB0;

	// `mov eax, [edx+0x190]` / `call eax` in Actor::TryDropWeapon: process vtbl GetWeaponNode call, 8 bytes. (EXE)
	constexpr std::uintptr_t kTryDrop_GetWeaponNodeCall = 0x89F68B;

	// `jbe` (76 17) in Actor::Kill, the iMaxHiPerfCombatCount check. (ST, ID; EXE)
	constexpr std::uintptr_t kKill_NumberOfCombatantsJump = 0x89F177;

	// `jb` (72 17) in Actor::Kill, the iDeathDropWeaponChance roll. (ST, ID; EXE)
	constexpr std::uintptr_t kKill_DropChanceJump = 0x89F1E0;

	// Kill Cam and VATS

	// VATS state object. (EXE: mode getter 0x44DDC0 reads +0x08, used by Actor::Kill)
	constexpr std::uintptr_t kVATS = 0x11F2250;
	constexpr std::uintptr_t kVATS_Mode = 0x08;  // UInt32, 0 = off, 4 = playback (EXE)
	constexpr std::uint32_t kVATSMode_Playback = 4;

	// float, seconds left of the player's slow motion camera, above 0 while it runs. (EXE: PlayerCharacter::IsInSlowMo 0x7D1360)
	constexpr std::uintptr_t kPlayer_SlowMotionTimer = 0xE18;

	// void __thiscall PlayerCharacter::SetSlowMotionCamera(Actor* target, float seconds, bool isKillShot, int limb), ret 0x10. Starts the kill cam. (EXE)
	constexpr std::uintptr_t kPlayer_SetSlowMotionCamera = 0x93E530;

	// Call to PlayerCharacter::SetSlowMotionCamera at the end of Actor::Kill, the only caller. (EXE)
	constexpr std::uintptr_t kKill_SlowMotionCameraCall = 0x89F419;

	// TESForm
	constexpr std::uintptr_t kForm_TypeID = 0x04;  // UInt8 (JIP)
	constexpr std::uintptr_t kForm_Flags = 0x08;  // UInt32 (JIP)
	constexpr std::uintptr_t kForm_RefID = 0x0C;  // UInt32 (JIP)

	constexpr std::uint8_t kFormType_Weapon = 0x28;  // TESObjectWEAP (JIP)
	constexpr std::uint8_t kFormType_Character = 0x3B;  // (JIP)
	constexpr std::uint8_t kFormType_Creature = 0x3C;  // (JIP)

	constexpr std::uint32_t kFormFlag_NoAIAcquire = 0x02000000;  // Reference flag No AI Acquire (Famine)

	// TESObjectREFR
	constexpr std::uintptr_t kRefr_BaseForm = 0x20;  // TESForm* (JIP)
	constexpr std::uintptr_t kRefr_Position = 0x30;  // NiVector3 (JIP)
	constexpr std::uintptr_t kRefr_ExtraDataList = 0x44;  // ExtraDataList (JIP)
	constexpr std::uintptr_t kRefr_GetHealth = 0x568AD0;  // float __thiscall(), extra health or base health, -1 without health (EXE)

	// ExtraDataList
	constexpr std::uintptr_t kExtraDataList_SetHealth = 0x419970;  // void __thiscall(float health), adds ExtraHealth if missing (EXE: ret 4)

	// Actor
	constexpr std::uintptr_t kActor_BaseProcess = 0x68;  // BaseProcess* (JIP)
	constexpr std::uintptr_t kActor_LifeState = 0x108;  // UInt32, 1 = dying, 2 = dead (JIP)
	constexpr std::uintptr_t kActor_IsPlayerTeammate = 0x18D;  // UInt8 (JIP; EXE 0x566950)
	constexpr std::uintptr_t kActorVtbl_GetProjectileNode = 0x20C;  // NiNode* __thiscall() (JIP; EXE)
	constexpr std::uintptr_t kActorVtbl_GetBipedAnim = 0x1E8;  // BipedAnim* __thiscall(), Character only (JIP; EXE)

	constexpr std::uint32_t kLifeState_Dying = 1;
	constexpr std::uint32_t kLifeState_Dead = 2;

	// BaseProcess
	constexpr std::uintptr_t kProcess_Level = 0x28;  // UInt32, 0 = high (JIP)
	constexpr std::uintptr_t kProcessVtbl_GetWeaponInfo = 0x148;  // ContChangesEntry* __thiscall() (JIP; EXE)

	// NiNode* __thiscall(BipedAnim*). Returns BipedAnim::GetParentBone(Weapon) (0x4AB230, JG) for a biped, else the weapon node field. (JIP; EXE: ret 4)
	constexpr std::uintptr_t kProcessVtbl_GetWeaponNode = 0x190;

	// MuzzleFlash* __thiscall(). (JIP; EXE 0x8D9300)
	constexpr std::uintptr_t kHighProcessVtbl_GetMuzzleFlash = 0x6B8;

	// MiddleHighProcess
	constexpr std::uintptr_t kMiddleHighProcess_WeaponNode = 0x12C;  // NiNode* (JIP; EXE 0x922AF0)
	constexpr std::uintptr_t kMiddleHighProcess_ProjectileNode = 0x130;  // NiNode* (JIP)
	constexpr std::uint32_t kProcessLevel_MiddleHigh = 1;  // (JIP)

	// HighProcess
	constexpr std::uintptr_t kHighProcess_WeaponInfo = 0x114;  // ContChangesEntry*, equipped weapon entry (JIP)
	constexpr std::uintptr_t kHighProcess_AmmoInfo = 0x118;  // ContChangesEntry*, equipped ammo entry (JIP)

	// ContChangesEntry
	constexpr std::uintptr_t kEntry_Form = 0x08;  // TESForm* (JIP; EXE 0x44DDC0)

	// TESObjectWEAP
	constexpr std::uintptr_t kWeapon_BaseHealth = 0x098;  // UInt32, TESHealthForm at 0x94 (EXE)
	constexpr std::uintptr_t kWeapon_Type = 0x0F4;  // UInt8 (JIP)
	constexpr std::uintptr_t kWeapon_Flags1 = 0x100;  // UInt8 (JIP)
	constexpr std::uintptr_t kWeapon_MinSpread = 0x104;  // float, degrees (JIP)
	constexpr std::uintptr_t kWeapon_Spread = 0x108;  // float, degrees (JIP)
	constexpr std::uintptr_t kWeapon_Projectile = 0x118;  // BGSProjectile* (JIP)
	constexpr std::uintptr_t kWeapon_FireRate = 0x134;  // float, shots per second (JIP)

	constexpr std::uint8_t kWeaponFlag1_Automatic = 0x02;  // (JIP)
	constexpr std::uint8_t kWeaponFlag1_CantDrop = 0x08;  // Record flag Can't Drop (JIP; EXE 0x891B70)
	constexpr std::uint8_t kWeaponFlag1_Embedded = 0x20;  // Record flag Embedded Weapon (JIP; EXE 0x46E8C0)

	// BGSProjectile
	constexpr std::uintptr_t kProjectileBase_Flags = 0x60;  // UInt16 (JIP)
	constexpr std::uintptr_t kProjectileBase_MuzzleFlashModelPath = 0xB8;  // const char*, TESModel at 0xB4 (JIP; EXE 0x6AB360)

	constexpr std::uint16_t kProjectileFlag_MuzzleFlash = 0x08;  // (JIP; EXE 0x9BAF30)

	// Weapon Types (JIP)
	constexpr std::uint8_t kWeaponType_OneHandPistol = 3;
	constexpr std::uint8_t kWeaponType_TwoHandLauncher = 9;

	// NiAVObject
	constexpr std::uintptr_t kNiObjectVtbl_GetAsNiNode = 0x0C;  // Entry that returns the object itself for a node (JIP IS_NODE)
	constexpr std::uintptr_t kNiObject_Parent = 0x18;  // NiNode* (JIP)
	constexpr std::uintptr_t kNiObject_CollisionObject = 0x1C;  // bhkNiCollisionObject* (JIP, ID)
	constexpr std::uintptr_t kNiObject_WorldBound = 0x20;  // NiBound*, bounding sphere of the subtree (JIP)
	constexpr std::uintptr_t kNiObject_WorldRotate = 0x68;  // NiMatrix33, row major (JIP)
	constexpr std::uintptr_t kNiObject_WorldTranslate = 0x8C;  // NiVector3 (JIP)
	constexpr std::uintptr_t kReturnThis = 0x6815C0;  // Vtable entry that returns the object itself (JIP ADDR_ReturnThis; EXE)

	// NiBound
	constexpr std::uintptr_t kNiBound_Center = 0x00;  // NiVector3 (JIP)
	constexpr std::uintptr_t kNiBound_Radius = 0x0C;  // float (JIP)

	// NiNode
	constexpr std::uintptr_t kNiNode_Children = 0xA0;  // NiAVObject** (JIP)
	constexpr std::uintptr_t kNiNode_NumberOfChildren = 0xA6;  // UInt16 (JIP)

	// Havok. A bhkNiCollisionObject holds a bhkWorldObject, which wraps an hkpWorldObject.
	constexpr std::uintptr_t kCollisionObject_WorldObject = 0x10;  // bhkWorldObject* (JIP, ID)
	constexpr std::uintptr_t kWorldObject_HavokObject = 0x08;  // hkpWorldObject* (JIP; EXE 0x4AE750)
	constexpr std::uintptr_t kWorldObjectVtbl_UpdateCollisionFilter = 0xC4;  // void __thiscall() (JIP; EXE 0xC9D5D0)
	constexpr std::uintptr_t kHavokObject_Type = 0x28;  // UInt8, 1 = rigid body, 2 = phantom (JIP)
	constexpr std::uintptr_t kHavokObject_FilterInfo = 0x2C;  // UInt32 (JIP, ST; EXE 0xC84880)

	constexpr std::uint8_t kHavokObjectType_RigidBody = 1;

	// hkpRigidBody (the Havok object of a bhkRigidBody). Velocities in Havok units per second, world space.
	constexpr std::uintptr_t kHavokRigidBody_MotionType = 0xE8;  // UInt8, mobile if bit 1 is set (JIP; EXE 0xC9C1EC)
	constexpr std::uintptr_t kHavokRigidBody_LinearVelocity = 0x1B0;  // hkVector4 (JIP)
	constexpr std::uintptr_t kHavokRigidBody_AngularVelocity = 0x1C0;  // hkVector4 (JIP)

	constexpr std::uint8_t kMotionType_MobileBit = 0x02;  // (JIP)

	// void __thiscall hkpRigidBody::Activate(). Wakes a body after a velocity write. (JIP; EXE)
	constexpr std::uintptr_t kHavokRigidBody_Activate = 0xC9C1D0;

	// void __thiscall bhkRigidBody::ApplyLinearImpulse(const hkVector4*), vector 16-byte aligned. (ID; EXE: ret 4)
	constexpr std::uintptr_t kRigidBody_ApplyLinearImpulse = 0x9B0C50;

	// Collision Filter Info
	// Layout: layer in bits 0-6, biped part in bits 8-12, no collision bit 14, linked bit 15, system group in bits 16-31.
	// bhkCollisionFilter (0xC84740) skips collisions between bodies of the same nonzero system group, unless both are linked or both are on a biped layer. (JIP; EXE)
	constexpr std::uint32_t kFilterInfo_LayerMask = 0x7F;
	constexpr std::uint32_t kFilterInfo_Linked = 0x8000;
	constexpr std::uint32_t kFilterInfo_GroupShift = 16;
	constexpr std::uint32_t kCollisionLayer_Biped = 8;  // (EXE 0x624070)
	constexpr std::uint32_t kCollisionLayer_BipedNoCC = 29;  // (EXE 0x624070)

}
