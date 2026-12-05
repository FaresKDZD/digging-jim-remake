#include "Cave/Map/Map.h"
#include "Cave/Entity/Jim.h"
#include "Cave/Entity/Magma.h"
#include "Cave/Entity/Snow.h"
#include "Cave/Entity/SnowBoulder.h"
#include "Cave/Entity/Genom.h"
#include <algorithm>
#include <cmath>

int Cave::Map::inventoryCount(Cave::Entity::Type type) const {
	using T = Cave::Entity::Type;
	switch (type) {
	case T::HollowDiamond:  return m_hollowCarried;
	case T::TimeBomb:       return m_timeBombsCarried;
	case T::Landmine:       return m_landminesCarried;
	case T::Buildit:        return m_builditsCarried;
	case T::Key:            return m_keysCarried;
	case T::MacowEgg:       return m_macowEggsCarried;
	case T::MacowEggCooked: return m_macowCookedEggsCarried;
	case T::TrapEmpty:      return m_emptyTrapsCarried;
	case T::TrapFull:       return static_cast<int>(m_fullTrapsCarried.size());
	case T::Pet: {
		int n = 0;
		for (const InventorySlot& s : m_inventoryOrder) {
			if (s.type == T::Pet)
				n += s.count;
		}
		return n;
	}
	default:                return 0;
	}
}

int Cave::Map::inventoryCount(const InventorySlot& slot) const {
	return slot.count;
}

void Cave::Map::setInventorySelectedIndex(int index) {
	const int n = static_cast<int>(m_inventoryOrder.size());
	if (n <= 0) {
		m_inventorySelected = 0;
		return;
	}
	if (index < 0) index = n - 1;
	if (index >= n) index = 0;
	m_inventorySelected = index;
}

Cave::Map::InventorySlot Cave::Map::inventorySelectedSlot() const {
	if (m_inventoryOrder.empty()) return {};
	const int i = std::clamp(m_inventorySelected, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
	return m_inventoryOrder[static_cast<size_t>(i)];
}

Cave::Entity::Type Cave::Map::inventorySelectedType() const {
	return inventorySelectedSlot().type;
}

bool Cave::Map::inventoryStacksMergeable(const InventorySlot& a, const InventorySlot& b) {
	if (a.type != b.type) return false;
	// Pets never stack ? each collected pet keeps its own inventory row + look.
	if (a.type == Cave::Entity::Type::Pet)
		return false;
	// Full traps stay split by contained monster/look; everything else merges by type.
	if (a.type == Cave::Entity::Type::TrapFull)
		return a.sameKind(b);
	return true;
}

void Cave::Map::consolidateInventoryStacks() {
	if (m_inventoryOrder.size() < 2) return;

	const int keepIdx = std::clamp(
		m_inventorySelected, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
	InventorySlot keepKind = m_inventoryOrder[static_cast<size_t>(keepIdx)];

	for (int i = 0; i < static_cast<int>(m_inventoryOrder.size()); ++i) {
		while (m_inventoryOrder[static_cast<size_t>(i)].count < InventorySlot::STACK_MAX) {
			int donor = -1;
			for (int j = i + 1; j < static_cast<int>(m_inventoryOrder.size()); ++j) {
				if (inventoryStacksMergeable(
						m_inventoryOrder[static_cast<size_t>(i)],
						m_inventoryOrder[static_cast<size_t>(j)])) {
					donor = j;
					break;
				}
			}
			if (donor < 0) break;

			InventorySlot& dst = m_inventoryOrder[static_cast<size_t>(i)];
			InventorySlot& src = m_inventoryOrder[static_cast<size_t>(donor)];
			const int room = InventorySlot::STACK_MAX - dst.count;
			const int moved = std::min(room, src.count);
			dst.count += moved;
			src.count -= moved;
			if (src.count <= 0)
				m_inventoryOrder.erase(m_inventoryOrder.begin() + donor);
		}
	}

	// Keep selection on the same kind after merges/erases.
	int newSelected = 0;
	bool found = false;
	for (int i = 0; i < static_cast<int>(m_inventoryOrder.size()); ++i) {
		if (inventoryStacksMergeable(m_inventoryOrder[static_cast<size_t>(i)], keepKind)) {
			newSelected = i;
			found = true;
			break;
		}
	}
	if (!m_inventoryOrder.empty())
		m_inventorySelected = found
			? newSelected
			: std::clamp(keepIdx, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
	else
		m_inventorySelected = 0;
}

void Cave::Map::noteInventoryCollect(Cave::Entity::Type type) {
	using T = Cave::Entity::Type;
	switch (type) {
	case T::HollowDiamond:
	case T::TimeBomb:
	case T::Landmine:
	case T::Key:
	case T::MacowEgg:
	case T::MacowEggCooked:
	case T::TrapEmpty:
		break;
	default:
		return;
	}
	consolidateInventoryStacks();
	// Fill the oldest incomplete stack of this type before opening a new one.
	for (int i = 0; i < static_cast<int>(m_inventoryOrder.size()); ++i) {
		InventorySlot& existing = m_inventoryOrder[static_cast<size_t>(i)];
		if (existing.type == type && existing.count < InventorySlot::STACK_MAX) {
			existing.count++;
			return;
		}
	}
	m_inventoryOrder.push_back(InventorySlot{ type, 0, 0, 1 });
	if (m_inventoryOrder.size() == 1)
		m_inventorySelected = 0;
}

void Cave::Map::noteInventoryCollectBuildit(int variant) {
	using B = Cave::Entity::Buildit;
	const int frame = B::frameOf(variant);
	consolidateInventoryStacks();
	// Fill any incomplete Buildit stack first (variant does not split stacks).
	for (int i = 0; i < static_cast<int>(m_inventoryOrder.size()); ++i) {
		InventorySlot& existing = m_inventoryOrder[static_cast<size_t>(i)];
		if (existing.type == Cave::Entity::Type::Buildit
			&& existing.count < InventorySlot::STACK_MAX) {
			existing.count++;
			return;
		}
	}
	m_inventoryOrder.push_back(InventorySlot{
		Cave::Entity::Type::Buildit, 0, frame, 1 });
	if (m_inventoryOrder.size() == 1)
		m_inventorySelected = 0;
}

void Cave::Map::noteInventoryCollectPet(int look) {
	using P = Cave::Entity::Pet;
	const int packed = P::hasLookBits(look) ? look : P::randomLook();
	// Always a fresh row ? pets never stack (look stays on trapLook).
	m_inventoryOrder.push_back(InventorySlot{ Cave::Entity::Type::Pet, 0, packed, 1 });
	if (m_inventoryOrder.size() == 1)
		m_inventorySelected = 0;
}

void Cave::Map::noteInventoryCollectTrap(const FullTrapPayload& payload) {
	const InventorySlot kind{
		Cave::Entity::Type::TrapFull,
		payload.monsterType,
		payload.look,
		0
	};
	consolidateInventoryStacks();
	// Fill the oldest incomplete matching trap stack before opening a new one.
	for (int i = 0; i < static_cast<int>(m_inventoryOrder.size()); ++i) {
		InventorySlot& existing = m_inventoryOrder[static_cast<size_t>(i)];
		if (existing.sameKind(kind) && existing.count < InventorySlot::STACK_MAX) {
			existing.count++;
			return;
		}
	}
	m_inventoryOrder.push_back(InventorySlot{
		Cave::Entity::Type::TrapFull,
		payload.monsterType,
		payload.look,
		1
	});
	if (m_inventoryOrder.size() == 1)
		m_inventorySelected = 0;
}

void Cave::Map::pruneInventoryOrder() {
	if (m_inventoryOrder.empty()) {
		m_inventorySelected = 0;
		return;
	}
	const int keepIdx = std::clamp(
		m_inventorySelected, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
	std::vector<InventorySlot> next;
	next.reserve(m_inventoryOrder.size());
	int newSelected = 0;
	bool kept = false;
	for (int i = 0; i < static_cast<int>(m_inventoryOrder.size()); ++i) {
		const InventorySlot& slot = m_inventoryOrder[static_cast<size_t>(i)];
		if (slot.count <= 0)
			continue;
		if (i == keepIdx) {
			newSelected = static_cast<int>(next.size());
			kept = true;
		}
		next.push_back(slot);
	}
	m_inventoryOrder = std::move(next);
	if (m_inventoryOrder.empty())
		m_inventorySelected = 0;
	else if (kept)
		m_inventorySelected = newSelected;
	else
		m_inventorySelected = std::clamp(keepIdx, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
}

bool Cave::Map::tryPlaceSelectedInventory(const int& cell) {
	if (!inBounds(cell) || !hasTrait(Cave::Entity::Trait::Empty, cell)) return false;
	pruneInventoryOrder();
	if (m_inventoryOrder.empty()) return false;
	const int sel = std::clamp(
		m_inventorySelected, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
	const InventorySlot slot = m_inventoryOrder[static_cast<size_t>(sel)];
	if (slot.type == Cave::Entity::Type::NoType || slot.count <= 0) return false;

	using T = Cave::Entity::Type;
	switch (slot.type) {
	case T::TimeBomb:
		m_timeBombsCarried--;
		setEntity(cell, Cave::Entity::TimeBomb());
		caveEntities[cell].targetIndex = Cave::Entity::TimeBomb::FUSE_TICKS;
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	case T::Landmine:
		m_landminesCarried--;
		setEntity(cell, Cave::Entity::Landmine());
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	case T::Buildit: {
		m_builditsCarried--;
		using B = Cave::Entity::Buildit;
		const int variant = (slot.trapLook >= B::FRAME_BASE
			&& slot.trapLook < B::FRAME_BASE + B::FRAME_COUNT)
			? slot.trapLook - B::FRAME_BASE
			: B::clampVariant(slot.trapLook);
		setEntity(cell, Cave::Entity::Buildit(variant));
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	}
	case T::HollowDiamond:
		m_hollowCarried--;
		setEntity(cell, Cave::Entity::HollowDiamond());
		m_game->soundManager.play(Sound::Effect::DiamondDrop);
		break;
	case T::MacowEgg:
		m_macowEggsCarried--;
		setEntity(cell, Cave::Entity::MacowEgg());
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	case T::MacowEggCooked:
		m_macowCookedEggsCarried--;
		setEntity(cell, Cave::Entity::MacowEggCooked());
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	case T::TrapEmpty:
		m_emptyTrapsCarried--;
		setEntity(cell, Cave::Entity::TrapEmpty());
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	case T::TrapFull: {
		auto it = std::find_if(m_fullTrapsCarried.begin(), m_fullTrapsCarried.end(),
			[&](const FullTrapPayload& p) {
				return p.monsterType == slot.trapMonster && p.look == slot.trapLook;
			});
		if (it == m_fullTrapsCarried.end()) return false;
		const FullTrapPayload payload = *it;
		m_fullTrapsCarried.erase(it);
		const auto monster = static_cast<Cave::Entity::Type>(payload.monsterType);
		setEntity(cell, Cave::Entity::TrapFull(
			Cave::Entity::isTrapCapturable(monster) ? monster : Cave::Entity::Type::Protozo,
			payload.look));
		caveEntities[cell].direction = payload.facing;
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	}
	case T::Key:
		return false;
	case T::Pet: {
		using P = Cave::Entity::Pet;
		setEntity(cell, Cave::Entity::Pet(
			P::hasLookBits(slot.trapLook) ? slot.trapLook : P::randomLook()));
		m_game->soundManager.play(Sound::Effect::Drop);
		break;
	}
	default:
		return false;
	}
	m_inventoryOrder[static_cast<size_t>(sel)].count--;
	notifyFusion5Stimulus(cell);
	pruneInventoryOrder();
	return true;
}

void Cave::Map::killPlayerAt(const int& index) {
	if (!inBounds(index)) return;
	const int pid = caveEntities[index].spawnCredit;
	if (pid >= 0 && pid < Net::MaxPlayers) {
		m_playerInvincible[static_cast<size_t>(pid)] = 0;
		m_playerPyrobe[static_cast<size_t>(pid)] = 0;
		m_playerLapis[static_cast<size_t>(pid)] = 0;
		m_playerPyrobeShootWait[static_cast<size_t>(pid)] = 0;
		m_playerParasite[static_cast<size_t>(pid)] = 0;
	}
	m_jimInvincibleFrames = 0;
	m_jimPyrobeFrames = 0;
	m_jimLapisFrames = 0;
	m_jimParasiteFrames = 0;
	m_jimParasiteOverlayFrame = -1;
	m_jimMagmaHeat = 0;
	m_jimMagmaForcedHeatFrames = 0;
	m_jimMagmaFireDrawFrame = -1;
	m_jimFreezeCold = 0;
	m_jimFreezeForcedFrames = 0;
	m_jimFreezeLockFrames = 0;
	m_jimFreezeDrawFrame = -1;
	m_jimBreath = {};
	ensureCosmicUnder();
	if (index >= 0 && index < static_cast<int>(m_cosmicOver.size())
		&& m_cosmicOver[static_cast<size_t>(index)].getType() == Cave::Entity::Type::Parasite)
		m_cosmicOver[static_cast<size_t>(index)] = Cave::Entity::Base();
	caveEntities[index].removeTrait(Cave::Entity::Trait::Indestructible);
	createExplosion(index);
}

void Cave::Map::noteJimMagmaDig() {
	using J = Cave::Entity::Jim;
	// Collect-dig has no into-slide ? keep heating for one dig-tick (~8 frames).
	m_jimMagmaForcedHeatFrames = std::max(m_jimMagmaForcedHeatFrames, J::MAGMA_FIRE_ANIM_DIV);
}

int Cave::Map::jimMagmaFireOverlayFrame() const {
	using J = Cave::Entity::Jim;
	if (m_jimMagmaHeat < J::MAGMA_HEAT_STAGE1)
		return -1;
	const int anim = (static_cast<int>(globalCounter) / J::MAGMA_FIRE_ANIM_DIV) % 4;
	if (m_jimMagmaHeat < J::MAGMA_HEAT_STAGE2)
		return anim;           // frames 0-3
	return 4 + anim;           // frames 4-7
}

void Cave::Map::updateJimMagmaOverheat() {
	using J = Cave::Entity::Jim;
	using M = Cave::Entity::Magma;

	if (m_state != Cave::State::Play || editorIdle()) {
		m_jimMagmaHeat = 0;
		m_jimMagmaForcedHeatFrames = 0;
		m_jimMagmaFireDrawFrame = -1;
		return;
	}

	bool heating = false;
	if (m_jimMagmaForcedHeatFrames > 0) {
		heating = true;
		m_jimMagmaForcedHeatFrames--;
	}

	const int jim = m_jimIndex;
	if (inBounds(jim) && getEntityType(jim) == Cave::Entity::Type::Jim
		&& !Cave::Entity::isActiveJimlinShip(getEntityType(jim))) {
		// Entering / standing in water dumps magma heat instantly.
		if (isWaterCell(jim)) {
			m_jimMagmaHeat = 0;
			m_jimMagmaForcedHeatFrames = 0;
			m_jimMagmaFireDrawFrame = -1;
			return;
		}
		const auto& ent = caveEntities[jim];
		if (ent.isIntoTransition()) {
			const int prev = ent.getPreviousTextureIndex();
			if (prev >= M::FRAME_BASE && prev < M::FRAME_BASE + M::FRAME_COUNT)
				heating = true;
		}
	}
	else {
		// No Jim to kill ? just cool leftover heat.
		if (m_jimMagmaHeat > 0)
			m_jimMagmaHeat = std::max(0, m_jimMagmaHeat - J::MAGMA_HEAT_COOL_RATE);
		m_jimMagmaFireDrawFrame = -1;
		return;
	}

	if (heating)
		m_jimMagmaHeat = std::min(J::MAGMA_HEAT_MAX, m_jimMagmaHeat + 1);
	else if (m_jimMagmaHeat > 0)
		m_jimMagmaHeat = std::max(0, m_jimMagmaHeat - J::MAGMA_HEAT_COOL_RATE);

	m_jimMagmaFireDrawFrame = jimMagmaFireOverlayFrame();

	if (m_jimMagmaHeat >= J::MAGMA_HEAT_MAX) {
		killPlayerAt(jim);
		return;
	}
}

void Cave::Map::noteJimSnowDig() {
	using J = Cave::Entity::Jim;
	if (m_jimFreezeLockFrames > 0) return;
	m_jimFreezeForcedFrames = std::max(m_jimFreezeForcedFrames, J::FREEZE_OVERLAY_ANIM_DIV);
}

Cave::Map::JimlinClimate& Cave::Map::jimlinClimateFor(const int& index) {
	int& id = caveEntities[index].stuckTicks;
	if (id <= 0)
		id = m_nextJimlinBreathId++;
	return m_jimlinClimate[id];
}

const Cave::Map::JimlinClimate* Cave::Map::jimlinClimateForConst(const int& index) const {
	const int id = caveEntities[index].stuckTicks;
	if (id <= 0) return nullptr;
	const auto it = m_jimlinClimate.find(id);
	if (it == m_jimlinClimate.end()) return nullptr;
	return &it->second;
}

void Cave::Map::noteJimlinMagmaDig(const int& index) {
	using J = Cave::Entity::Jim;
	if (!inBounds(index) || !Cave::Entity::isJimlin(getEntityType(index))) return;
	JimlinClimate& c = jimlinClimateFor(index);
	c.magmaForced = std::max(c.magmaForced, J::MAGMA_FIRE_ANIM_DIV);
}

void Cave::Map::noteJimlinSnowDig(const int& index) {
	using J = Cave::Entity::Jim;
	if (!inBounds(index) || !Cave::Entity::isJimlin(getEntityType(index))) return;
	JimlinClimate& c = jimlinClimateFor(index);
	if (c.freezeLock > 0) return;
	c.freezeForced = std::max(c.freezeForced, J::FREEZE_OVERLAY_ANIM_DIV);
}

void Cave::Map::noteJimlinDirtDig(const int& jimlinIndex, Cave::Entity::Type dugType) {
	if (dugType == Cave::Entity::Type::Magma)
		noteJimlinMagmaDig(jimlinIndex);
	else if (dugType == Cave::Entity::Type::Snow)
		noteJimlinSnowDig(jimlinIndex);
}

bool Cave::Map::isJimlinFreezeLocked(const int& index) const {
	const JimlinClimate* c = jimlinClimateForConst(index);
	return c && c->freezeLock > 0;
}

void Cave::Map::updateJimlinClimate() {
	using J = Cave::Entity::Jim;
	using M = Cave::Entity::Magma;
	using S = Cave::Entity::Snow;

	m_jimlinClimateDraws.clear();

	if (m_state != Cave::State::Play || editorIdle()) {
		m_jimlinClimate.clear();
		return;
	}

	// Collect live jimlin cells first (not in ships ? ship occupants skip dig FX).
	std::vector<int> jimlins;
	jimlins.reserve(16);
	for (int i = 0; i < width * height; ++i) {
		if (!Cave::Entity::isJimlin(getEntityType(i))) continue;
		if (jimlinInShip(i)) continue;
		jimlins.push_back(i);
	}

	for (int cell : jimlins) {
		JimlinClimate& c = jimlinClimateFor(cell);
		c.cell = cell;

		int px = (cell % width) * 32;
		int py = (cell / width) * 32;
		const auto& ent = caveEntities[static_cast<size_t>(cell)];
		if (ent.isTransitioning()) {
			const int disp = ent.getTransitionDisplacement();
			switch (ent.getTransitionDirection()) {
			case Cave::Entity::Direction::RIGHT: px = (cell % width) * 32 + disp - 32; break;
			case Cave::Entity::Direction::LEFT:  px = (cell % width) * 32 + 32 - disp; break;
			case Cave::Entity::Direction::DOWN:  py = (cell / width) * 32 + disp - 32; break;
			case Cave::Entity::Direction::UP:    py = (cell / width) * 32 + 32 - disp; break;
			default: break;
			}
		}
		c.drawPos = { static_cast<float>(px), static_cast<float>(py) };

		// Water dumps magma heat instantly (same as Jim).
		if (isWaterCell(cell)) {
			c.magmaHeat = 0;
			c.magmaForced = 0;
			c.fireDrawFrame = -1;
		}
		else {
			bool heating = false;
			if (c.magmaForced > 0) {
				heating = true;
				c.magmaForced--;
			}
			if (ent.isIntoTransition()) {
				const int prev = ent.getPreviousTextureIndex();
				if (prev >= M::FRAME_BASE && prev < M::FRAME_BASE + M::FRAME_COUNT)
					heating = true;
			}
			if (heating)
				c.magmaHeat = std::min(J::MAGMA_HEAT_MAX, c.magmaHeat + 1);
			else if (c.magmaHeat > 0)
				c.magmaHeat = std::max(0, c.magmaHeat - J::MAGMA_HEAT_COOL_RATE);

			if (c.magmaHeat < J::MAGMA_HEAT_STAGE1)
				c.fireDrawFrame = -1;
			else {
				const int anim = (static_cast<int>(globalCounter) / J::MAGMA_FIRE_ANIM_DIV) % 4;
				c.fireDrawFrame = (c.magmaHeat < J::MAGMA_HEAT_STAGE2) ? anim : (4 + anim);
			}

			if (c.magmaHeat >= J::MAGMA_HEAT_MAX) {
				createExplosion(cell);
				continue;
			}
		}

		// Snow freeze / impact lock.
		if (c.freezeLock > 0) {
			c.freezeCold = J::FREEZE_COLD_MAX;
			c.freezeForced = 0;
			c.freezeLock--;
			if (c.freezeLock == 0)
				c.freezeCold = J::FREEZE_COLD_MAX - 1;
			c.freezeDrawFrame = 2
				+ ((static_cast<int>(globalCounter) / J::FREEZE_OVERLAY_ANIM_DIV) % 2);
		}
		else {
			bool freezing = false;
			if (c.freezeForced > 0) {
				freezing = true;
				c.freezeForced--;
			}
			if (ent.isIntoTransition()) {
				const int prev = ent.getPreviousTextureIndex();
				if (prev >= S::FRAME_BASE && prev < S::FRAME_BASE + S::FRAME_COUNT)
					freezing = true;
			}
			if (freezing)
				c.freezeCold = std::min(J::FREEZE_COLD_MAX, c.freezeCold + 1);
			else if (c.freezeCold > 0)
				c.freezeCold = std::max(0, c.freezeCold - J::FREEZE_COLD_COOL_RATE);

			if (c.freezeCold >= J::FREEZE_COLD_MAX && c.freezeLock == 0) {
				c.freezeCold = J::FREEZE_COLD_MAX;
				c.freezeLock = J::FREEZE_LOCK_FRAMES;
				c.freezeForced = 0;
			}

			if (c.freezeCold < J::FREEZE_COLD_STAGE1)
				c.freezeDrawFrame = -1;
			else {
				const int pair = (static_cast<int>(globalCounter) / J::FREEZE_OVERLAY_ANIM_DIV) % 2;
				c.freezeDrawFrame = (c.freezeCold < J::FREEZE_COLD_STAGE2) ? pair : (2 + pair);
			}
		}

		if (c.magmaHeat >= J::MAGMA_HEAT_STAGE1 || c.freezeCold >= J::FREEZE_COLD_STAGE1
			|| c.freezeLock > 0 || c.fireDrawFrame >= 0 || c.freezeDrawFrame >= 0)
			m_jimlinClimateDraws.push_back(c);
	}
}

int Cave::Map::jimFreezeOverlayFrame() const {
	using J = Cave::Entity::Jim;
	if (m_jimFreezeLockFrames > 0) {
		// Full freeze: loop second pair (frames 2-3).
		return 2 + ((static_cast<int>(globalCounter) / J::FREEZE_OVERLAY_ANIM_DIV) % 2);
	}
	if (m_jimFreezeCold < J::FREEZE_COLD_STAGE1)
		return -1;
	const int pair = (static_cast<int>(globalCounter) / J::FREEZE_OVERLAY_ANIM_DIV) % 2;
	if (m_jimFreezeCold < J::FREEZE_COLD_STAGE2)
		return pair;           // phase 1: frames 0-1
	return 2 + pair;           // phase 2: frames 2-3
}

void Cave::Map::updateJimSnowFreeze() {
	using J = Cave::Entity::Jim;
	using S = Cave::Entity::Snow;

	if (m_state != Cave::State::Play || editorIdle()) {
		m_jimFreezeCold = 0;
		m_jimFreezeForcedFrames = 0;
		m_jimFreezeLockFrames = 0;
		m_jimFreezeDrawFrame = -1;
		return;
	}

	const int jim = m_jimIndex;
	const bool hasJim = inBounds(jim) && getEntityType(jim) == Cave::Entity::Type::Jim
		&& !Cave::Entity::isActiveJimlinShip(getEntityType(jim));

	// Locked at max: hold full overlay, count down, then allow cool/move.
	if (m_jimFreezeLockFrames > 0) {
		m_jimFreezeCold = J::FREEZE_COLD_MAX;
		m_jimFreezeForcedFrames = 0;
		m_jimFreezeLockFrames--;
		if (m_jimFreezeLockFrames == 0)
			m_jimFreezeCold = J::FREEZE_COLD_MAX - 1; // unlock into cool-down, not instant re-lock
		m_jimFreezeDrawFrame = jimFreezeOverlayFrame();
		if (!hasJim)
			m_jimFreezeDrawFrame = -1;
		return;
	}

	bool freezing = false;
	if (m_jimFreezeForcedFrames > 0) {
		freezing = true;
		m_jimFreezeForcedFrames--;
	}

	if (hasJim) {
		const auto& ent = caveEntities[jim];
		if (ent.isIntoTransition()) {
			const int prev = ent.getPreviousTextureIndex();
			if (prev >= S::FRAME_BASE && prev < S::FRAME_BASE + S::FRAME_COUNT)
				freezing = true;
		}
	}
	else {
		if (m_jimFreezeCold > 0)
			m_jimFreezeCold = std::max(0, m_jimFreezeCold - J::FREEZE_COLD_COOL_RATE);
		m_jimFreezeDrawFrame = -1;
		return;
	}

	if (freezing)
		m_jimFreezeCold = std::min(J::FREEZE_COLD_MAX, m_jimFreezeCold + 1);
	else if (m_jimFreezeCold > 0)
		m_jimFreezeCold = std::max(0, m_jimFreezeCold - J::FREEZE_COLD_COOL_RATE);

	if (m_jimFreezeCold >= J::FREEZE_COLD_MAX && m_jimFreezeLockFrames == 0) {
		m_jimFreezeCold = J::FREEZE_COLD_MAX;
		m_jimFreezeLockFrames = J::FREEZE_LOCK_FRAMES;
		m_jimFreezeForcedFrames = 0;
	}

	m_jimFreezeDrawFrame = jimFreezeOverlayFrame();
}

void Cave::Map::spawnSnowBoulderImpactFreeze(const int& center) {
	if (!inBounds(center)) return;
	using SB = Cave::Entity::SnowBoulder;
	ImpactFreezeZone z;
	z.center = center;
	z.radius = 1;
	z.expandFrames = 0;
	z.holdFrames = SB::IMPACT_ZONE_FRAMES;
	z.shrinkFrames = 0;
	m_impactFreezeZones.push_back(z);
	if (m_impactMonsterFreeze.size() != static_cast<size_t>(width * height))
		m_impactMonsterFreeze.assign(static_cast<size_t>(width * height), 0);
}

void Cave::Map::spawnYetiFreezeTrail(const int& cell) {
	if (!inBounds(cell)) return;
	using Y = Cave::Entity::Yeti;
	ImpactFreezeZone z;
	z.center = cell;
	z.radius = 0;
	z.expandFrames = 0;
	z.holdFrames = Y::TRAIL_FRAMES;
	z.shrinkFrames = 0;
	m_impactFreezeZones.push_back(z);
	if (m_impactMonsterFreeze.size() != static_cast<size_t>(width * height))
		m_impactMonsterFreeze.assign(static_cast<size_t>(width * height), 0);
}

void Cave::Map::spawnSnowStormFreeze(const int& center) {
	if (!inBounds(center)) return;
	using SS = Cave::Entity::SnowStorm;
	ImpactFreezeZone z;
	z.center = center;
	z.radius = SS::STORM_RADIUS;
	z.expandFrames = SS::STORM_EXPAND_FRAMES;
	z.holdFrames = std::max(0, SS::STORM_HOLD_FRAMES);
	z.shrinkFrames = SS::STORM_SHRINK_FRAMES;
	z.convertTerrain = true;
	z.lastGrowRadius = -1;
	m_impactFreezeZones.push_back(z);
	if (m_impactMonsterFreeze.size() != static_cast<size_t>(width * height))
		m_impactMonsterFreeze.assign(static_cast<size_t>(width * height), 0);
}

int Cave::Map::impactFreezeGrowRadius(const ImpactFreezeZone& z) const {
	const int maxR = std::max(0, z.radius);
	if (z.expandFrames <= 0)
		return maxR;
	if (z.age <= 0)
		return 0;
	if (z.age >= z.expandFrames)
		return maxR;
	// Spread age across rings 0..maxR inclusive.
	return std::min(maxR, (z.age * (maxR + 1) - 1) / z.expandFrames);
}

int Cave::Map::impactFreezeClearRadius(const ImpactFreezeZone& z) const {
	if (z.shrinkFrames <= 0)
		return -1;
	const int shrinkStart = z.expandFrames + z.holdFrames;
	if (z.age < shrinkStart)
		return -1;
	const int maxR = std::max(0, z.radius);
	const int shrinkAge = z.age - shrinkStart;
	if (shrinkAge >= z.shrinkFrames)
		return maxR;
	// Clear from center outward: 0..maxR.
	return std::min(maxR, (shrinkAge * (maxR + 1)) / z.shrinkFrames);
}

bool Cave::Map::impactFreezeCellActive(const ImpactFreezeZone& z, int cell) const {
	if (!inBounds(z.center) || !inBounds(cell)) return false;
	if (z.age >= z.totalFrames()) return false;
	const int cx = z.center % width;
	const int cy = z.center / width;
	const int ix = cell % width;
	const int iy = cell / width;
	const int dist = std::max(std::abs(ix - cx), std::abs(iy - cy));
	if (dist > std::max(0, z.radius)) return false;
	if (dist > impactFreezeGrowRadius(z)) return false;
	const int clearR = impactFreezeClearRadius(z);
	if (clearR >= 0 && dist <= clearR) return false;
	return true;
}

void Cave::Map::convertTerrainUnderSnowStormWave(const ImpactFreezeZone& z, int growRadius) {
	if (!z.convertTerrain || !inBounds(z.center)) return;
	const int maxR = std::max(0, z.radius);
	const int fromR = z.lastGrowRadius + 1;
	const int toR = std::clamp(growRadius, 0, maxR);
	if (fromR > toR) return;
	const int cx = z.center % width;
	const int cy = z.center / width;
	for (int dist = fromR; dist <= toR; ++dist) {
		for (int dy = -dist; dy <= dist; ++dy) {
			for (int dx = -dist; dx <= dist; ++dx) {
				if (std::max(std::abs(dx), std::abs(dy)) != dist) continue;
				const int x = cx + dx;
				const int y = cy + dy;
				if (x < 0 || y < 0 || x >= width || y >= height) continue;
				const int cell = y * width + x;
				const Cave::Entity::Type type = getEntityType(cell);
				if (type == Cave::Entity::Type::Dirt
					|| type == Cave::Entity::Type::Moss
					|| type == Cave::Entity::Type::Magma
					|| type == Cave::Entity::Type::Nebula
					|| type == Cave::Entity::Type::NebulaRegen) {
					setEntity(cell, Cave::Entity::Snow());
				}
			}
		}
	}
}

void Cave::Map::convertBouldersUnderSnowStormFreeze(const ImpactFreezeZone& z) {
	if (!z.convertTerrain || !inBounds(z.center)) return;
	const int cx = z.center % width;
	const int cy = z.center / width;
	const int r = std::max(0, z.radius);
	for (int dy = -r; dy <= r; ++dy) {
		for (int dx = -r; dx <= r; ++dx) {
			const int x = cx + dx;
			const int y = cy + dy;
			if (x < 0 || y < 0 || x >= width || y >= height) continue;
			const int cell = y * width + x;
			if (!impactFreezeCellActive(z, cell)) continue;
			const Cave::Entity::Type type = getEntityType(cell);
			if (type == Cave::Entity::Type::Boulder
				|| type == Cave::Entity::Type::MossyBoulder
				|| Cave::Entity::isHotBoulder(type)) {
				setEntity(cell, Cave::Entity::SnowBoulder());
			}
		}
	}
}

bool Cave::Map::cellInImpactFreezeZone(const int& index) const {
	if (!inBounds(index) || m_impactFreezeZones.empty()) return false;
	for (const ImpactFreezeZone& z : m_impactFreezeZones) {
		if (impactFreezeCellActive(z, index))
			return true;
	}
	return false;
}

bool Cave::Map::isImpactFreezeImmune(Cave::Entity::Type type) const {
	switch (type) {
	case Cave::Entity::Type::Yeti:
	case Cave::Entity::Type::Sleeper:
	case Cave::Entity::Type::SnowStorm:
	case Cave::Entity::Type::Angel:
	case Cave::Entity::Type::Chaos:
	case Cave::Entity::Type::Charger:
	case Cave::Entity::Type::ChargerBody:
	case Cave::Entity::Type::Soul:
	case Cave::Entity::Type::FunnelCrazed:
		return true;
	default:
		return false;
	}
}

bool Cave::Map::isMonsterImpactFrozen(const int& index) const {
	if (!inBounds(index)) return false;
	if (index >= static_cast<int>(m_impactMonsterFreeze.size())) return false;
	if (isImpactFreezeImmune(getEntityType(index))) return false;
	return m_impactMonsterFreeze[static_cast<size_t>(index)] > 0;
}

void Cave::Map::updateImpactFreeze() {
	using J = Cave::Entity::Jim;
	using SB = Cave::Entity::SnowBoulder;

	m_impactFreezeZoneDraws.clear();
	m_impactFreezeFallableOverdraws.clear();
	m_impactMonsterFreezeDraws.clear();

	if (m_state != Cave::State::Play || editorIdle()) {
		m_impactFreezeZones.clear();
		if (!m_impactMonsterFreeze.empty())
			std::fill(m_impactMonsterFreeze.begin(), m_impactMonsterFreeze.end(), 0);
		m_jimImpactFreezeLatched = false;
		return;
	}

	if (m_impactMonsterFreeze.size() != static_cast<size_t>(width * height))
		m_impactMonsterFreeze.assign(static_cast<size_t>(width * height), 0);

	// Advance wave age, convert newly covered terrain / any boulders in frost, then drop finished zones.
	for (ImpactFreezeZone& z : m_impactFreezeZones) {
		if (!inBounds(z.center) || z.totalFrames() <= 0) continue;
		const int growR = impactFreezeGrowRadius(z);
		if (z.convertTerrain && growR > z.lastGrowRadius) {
			convertTerrainUnderSnowStormWave(z, growR);
			z.lastGrowRadius = growR;
		}
		// Boulders can roll in after expand ? convert every frame while frost is active.
		convertBouldersUnderSnowStormFreeze(z);
		z.age++;
	}
	m_impactFreezeZones.erase(
		std::remove_if(m_impactFreezeZones.begin(), m_impactFreezeZones.end(),
			[](const ImpactFreezeZone& z) {
				return z.center < 0 || z.totalFrames() <= 0 || z.age >= z.totalFrames();
			}),
		m_impactFreezeZones.end());

	const int zonePair = (static_cast<int>(globalCounter) / J::FREEZE_OVERLAY_ANIM_DIV) % 2;

	// Newest zone wins on overlap ? walk zones newest?oldest and skip cells already drawn.
	std::vector<char> frostDrawn(static_cast<size_t>(width * height), 0);
	std::vector<char> overdrawDrawn(static_cast<size_t>(width * height), 0);

	// Ground frost only on Space/Water ? never on terrain (incl. Snow the storm
	// just created). Fallables/monsters still keep frost under them and overdraw.
	bool jimInZone = false;
	std::vector<char> jimlinInZone(static_cast<size_t>(width * height), 0);
	for (auto zit = m_impactFreezeZones.rbegin(); zit != m_impactFreezeZones.rend(); ++zit) {
		const ImpactFreezeZone& z = *zit;
		if (!inBounds(z.center)) continue;
		const int cx = z.center % width;
		const int cy = z.center / width;
		const int r = std::max(0, z.radius);
		for (int dy = -r; dy <= r; ++dy) {
			for (int dx = -r; dx <= r; ++dx) {
				const int x = cx + dx;
				const int y = cy + dy;
				if (x < 0 || y < 0 || x >= width || y >= height) continue;
				const int cell = y * width + x;
				if (!impactFreezeCellActive(z, cell)) continue;
				const Cave::Entity::Type type = getEntityType(cell);
				const bool frostFallable = isFallableEntity(cell);
				// Yeti/Sleeper path: frost under the occupant, then redraw them on top.
				// Include freeze-immune types that are not isMonster (Soul) and keep
				// Angel/Chaos/Charger/FunnelCrazed on the same underlay+overdraw path.
				const bool frostOccupant =
					isImpactFreezeImmune(type)
					|| (Cave::Entity::isMonster(type)
						&& type != Cave::Entity::Type::Coral
						&& type != Cave::Entity::Type::CoralBud);
				// Surface elixir is passable like water ? show frost under the strip overlay.
				const bool frostElixirSurface =
					(type == Cave::Entity::Type::Elixir && isElixirSurface(cell))
					|| isElixirSurfaceUnder(cell);
				const bool frostGround = type == Cave::Entity::Type::Space
					|| type == Cave::Entity::Type::Water
					|| frostElixirSurface
					|| frostFallable
					|| frostOccupant;

				if (frostGround && !frostDrawn[static_cast<size_t>(cell)]) {
					frostDrawn[static_cast<size_t>(cell)] = 1;
					WaterDraw frost;
					frost.x = static_cast<float>(x * 32);
					frost.y = static_cast<float>(y * 32);
					frost.frame = zonePair; // frames 0?1
					m_impactFreezeZoneDraws.push_back(frost);
				}
				if ((frostFallable || frostOccupant)
					&& !overdrawDrawn[static_cast<size_t>(cell)]) {
					const auto& ent = caveEntities[static_cast<size_t>(cell)];
					const int tex = ent.getCurrentTextureIndex();
					if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
						overdrawDrawn[static_cast<size_t>(cell)] = 1;
						int px = x * 32;
						int py = y * 32;
						if (ent.isTransitioning()) {
							const int disp = ent.getTransitionDisplacement();
							switch (ent.getTransitionDirection()) {
							case Cave::Entity::Direction::RIGHT: px = x * 32 + disp - 32; break;
							case Cave::Entity::Direction::LEFT:  px = x * 32 + 32 - disp; break;
							case Cave::Entity::Direction::DOWN:  py = y * 32 + disp - 32; break;
							case Cave::Entity::Direction::UP:    py = y * 32 + 32 - disp; break;
							default: break;
							}
						}
						MonsterFreezeDraw over;
						over.x = static_cast<float>(px);
						over.y = static_cast<float>(py);
						over.tex = tex;
						if (type == Cave::Entity::Type::Genom
							&& Cave::Entity::Genom::hasLook(ent)) {
							over.genomLook = ent.spawnCredit;
							over.genomFrame = Cave::Entity::Genom::frameFromBgTexture(tex);
						}
						m_impactFreezeFallableOverdraws.push_back(over);
					}
				}

				if (type == Cave::Entity::Type::Jim) {
					jimInZone = true;
					if (!m_jimImpactFreezeLatched && m_jimFreezeLockFrames <= 0) {
						m_jimFreezeCold = J::FREEZE_COLD_MAX;
						m_jimFreezeLockFrames = SB::IMPACT_FREEZE_FRAMES;
						m_jimFreezeForcedFrames = 0;
						m_jimImpactFreezeLatched = true;
						m_jimFreezeDrawFrame = jimFreezeOverlayFrame();
					}
				}
				else if (Cave::Entity::isJimlin(type) && !jimlinInShip(cell)) {
					jimlinInZone[static_cast<size_t>(cell)] = 1;
					JimlinClimate& jc = jimlinClimateFor(cell);
					if (!jc.impactFreezeLatched && jc.freezeLock <= 0) {
						jc.freezeCold = J::FREEZE_COLD_MAX;
						jc.freezeLock = SB::IMPACT_FREEZE_FRAMES;
						jc.freezeForced = 0;
						jc.impactFreezeLatched = true;
						jc.freezeDrawFrame = 2
							+ ((static_cast<int>(globalCounter) / J::FREEZE_OVERLAY_ANIM_DIV) % 2);
						jc.cell = cell;
						int px = (cell % width) * 32;
						int py = (cell / width) * 32;
						jc.drawPos = { static_cast<float>(px), static_cast<float>(py) };
						m_jimlinClimateDraws.push_back(jc);
					}
				}
				else if (type == Cave::Entity::Type::Puffer
					|| type == Cave::Entity::Type::PufferBody) {
					// Deflate and hold; refresh timer while frost covers any puff tile.
					int puff = cell;
					if (type == Cave::Entity::Type::PufferBody)
						puff = caveEntities[static_cast<size_t>(cell)].targetIndex;
					if (inBounds(puff) && getEntityType(puff) == Cave::Entity::Type::Puffer) {
						freezePufferIdle(puff);
						m_impactMonsterFreeze[static_cast<size_t>(puff)] = SB::IMPACT_FREEZE_FRAMES;
					}
				}
				else if (Cave::Entity::isWorm(type)) {
					// Any segment in frost freezes the whole worm (overlays on every part).
					std::vector<int> parts;
					collectWormParts(cell, parts);
					for (int part : parts) {
						if (!inBounds(part)) continue;
						int& freezeLeft = m_impactMonsterFreeze[static_cast<size_t>(part)];
						if (freezeLeft <= 0)
							freezeLeft = SB::IMPACT_FREEZE_FRAMES;
					}
				}
				else if (Cave::Entity::isMonster(type)
					&& !isImpactFreezeImmune(type)
					&& type != Cave::Entity::Type::Coral
					&& type != Cave::Entity::Type::CoralBud) {
					int& freezeLeft = m_impactMonsterFreeze[static_cast<size_t>(cell)];
					if (freezeLeft <= 0)
						freezeLeft = SB::IMPACT_FREEZE_FRAMES;
				}
			}
		}
	}

	if (!jimInZone)
		m_jimImpactFreezeLatched = false;
	for (int cell = 0; cell < width * height; ++cell) {
		if (!Cave::Entity::isJimlin(getEntityType(cell))) continue;
		JimlinClimate* jc = nullptr;
		const int id = caveEntities[cell].stuckTicks;
		if (id > 0) {
			auto it = m_jimlinClimate.find(id);
			if (it != m_jimlinClimate.end())
				jc = &it->second;
		}
		if (!jc) continue;
		if (!jimlinInZone[static_cast<size_t>(cell)])
			jc->impactFreezeLatched = false;
	}

	// Tick monster freeze timers and build draw list (WormBody included for full-length wash).
	for (int cell = 0; cell < width * height; ++cell) {
		int& freezeLeft = m_impactMonsterFreeze[static_cast<size_t>(cell)];
		if (freezeLeft <= 0) continue;
		const Cave::Entity::Type type = getEntityType(cell);
		if (!Cave::Entity::isMonster(type)
			|| isImpactFreezeImmune(type)
			|| type == Cave::Entity::Type::PufferBody) {
			freezeLeft = 0;
			continue;
		}
		freezeLeft--;

		const auto& ent = caveEntities[static_cast<size_t>(cell)];
		const int tex = ent.getCurrentTextureIndex();
		if (tex == Cave::Entity::NO_TEXTURE_INDEX) continue;

		int px = (cell % width) * 32;
		int py = (cell / width) * 32;
		if (ent.isTransitioning()) {
			const int disp = ent.getTransitionDisplacement();
			switch (ent.getTransitionDirection()) {
			case Cave::Entity::Direction::RIGHT: px = (cell % width) * 32 + disp - 32; break;
			case Cave::Entity::Direction::LEFT:  px = (cell % width) * 32 + 32 - disp; break;
			case Cave::Entity::Direction::DOWN:  py = (cell / width) * 32 + disp - 32; break;
			case Cave::Entity::Direction::UP:    py = (cell / width) * 32 + 32 - disp; break;
			default: break;
			}
		}

		MonsterFreezeDraw draw;
		draw.x = static_cast<float>(px);
		draw.y = static_cast<float>(py);
		draw.tex = tex;
		if (type == Cave::Entity::Type::Genom && Cave::Entity::Genom::hasLook(ent)) {
			draw.genomLook = ent.spawnCredit;
			draw.genomFrame = Cave::Entity::Genom::frameFromBgTexture(tex);
		}
		m_impactMonsterFreezeDraws.push_back(draw);
	}
}

bool Cave::Map::isJimBreathable(const int& index) const {
	if (!inBounds(index)) return true;
	const Cave::Entity::Type type = getEntityType(index);
	if (Cave::Entity::isJimlinShip(type) || Cave::Entity::isJimlinShipVariant(type))
		return true;
	// Open gates only grant air when dry; waterlogged gates use normal water rules.
	const bool wet = isWaterCell(index);
	if (!wet) {
		if (isPassableGate(index)) return true;
		if (index < static_cast<int>(m_coveredGate.size())) {
			const Cave::Entity::Type covered = m_coveredGate[static_cast<size_t>(index)].getType();
			if (covered == Cave::Entity::Type::Gate || covered == Cave::Entity::Type::PrivateGate)
				return true;
		}
	}
	if (isWaterSurface(index)) return true;
	if (wet) return false;
	return true;
}

int Cave::Map::jimBreathOverlayFrame() const {
	return m_jimBreath.drawFrame;
}

Cave::Map::BreathMeter& Cave::Map::breathMeterForJimlin(const int& index) {
	int& id = caveEntities[index].stuckTicks;
	if (id <= 0)
		id = m_nextJimlinBreathId++;
	return m_jimlinBreath[id];
}

const Cave::Map::BreathMeter* Cave::Map::breathMeterForJimlinConst(const int& index) const {
	const int id = caveEntities[index].stuckTicks;
	if (id <= 0) return nullptr;
	const auto it = m_jimlinBreath.find(id);
	if (it == m_jimlinBreath.end()) return nullptr;
	return &it->second;
}

bool Cave::Map::jimlinBreathCritical(const int& index) const {
	const BreathMeter* meter = breathMeterForJimlinConst(index);
	if (!meter) return false;
	// 9th strip frame: final 2s hold before the 10th / drown.
	return meter->drawFrame >= Cave::Entity::Jim::BREATH_OVERLAY_COUNT - 2;
}

bool Cave::Map::advanceBreathMeter(BreathMeter& meter, bool breathable) {
	using J = Cave::Entity::Jim;

	auto holdAfterFrame = [](int frame) {
		if (frame < 0) return J::BREATH_HOLD_LONG;
		return (frame % 2 == 1) ? J::BREATH_HOLD_SHORT : J::BREATH_HOLD_LONG;
	};
	auto snapRefillFrame = [](int frame) {
		if (frame < 0) return 0;
		if (frame % 2 != 0) frame--;
		return frame < 0 ? 0 : frame;
	};
	auto refillFrameAt = [&](int startFrame, int elapsed, int total) {
		if (total <= 0 || startFrame <= 0) return 0;
		const int start = snapRefillFrame(startFrame);
		if (start <= 0) return 0;
		const float t = std::min(1.f, static_cast<float>(elapsed) / static_cast<float>(total));
		const float raw = static_cast<float>(start) * (1.f - t);
		return snapRefillFrame(static_cast<int>(raw + 0.0001f));
	};

	if (!breathable) {
		if (meter.refillTotal > 0) {
			meter.drawFrame = refillFrameAt(meter.refillStartFrame,
				meter.refillElapsed, meter.refillTotal);
			meter.timer = holdAfterFrame(meter.drawFrame);
			meter.refillTotal = 0;
			meter.refillElapsed = 0;
			meter.refillStartFrame = 0;
		}
		else if (meter.drawFrame < 0) {
			meter.drawFrame = 0;
			meter.timer = J::BREATH_HOLD_LONG;
			meter.spent = 0;
		}

		meter.spent++;
		if (meter.timer > 0)
			meter.timer--;

		if (meter.timer <= 0) {
			// Already on the 10th frame after its final 0.125s hold ? drown.
			if (meter.drawFrame >= J::BREATH_OVERLAY_COUNT - 1)
				return true;
			meter.drawFrame++;
			// Landed on frame 10: hold the short beat, then drown (total 10.625s).
			if (meter.drawFrame >= J::BREATH_OVERLAY_COUNT - 1)
				meter.timer = J::BREATH_HOLD_SHORT;
			else
				meter.timer = holdAfterFrame(meter.drawFrame);
		}
		return false;
	}

	if (meter.spent > 0 && meter.refillTotal <= 0 && meter.drawFrame > 0) {
		meter.lastDive = meter.spent;
		meter.refillStartFrame = snapRefillFrame(meter.drawFrame);
		meter.refillTotal = std::max(1,
			static_cast<int>(static_cast<float>(meter.lastDive) * J::BREATH_REFILL_RATIO + 0.5f));
		meter.refillElapsed = 0;
		meter.timer = 0;
	}

	if (meter.refillTotal > 0) {
		meter.refillElapsed++;
		const int frame = refillFrameAt(meter.refillStartFrame,
			meter.refillElapsed, meter.refillTotal);
		meter.drawFrame = frame;
		if (meter.refillElapsed >= meter.refillTotal || frame <= 0)
			meter = {};
		return false;
	}

	meter = {};
	return false;
}

void Cave::Map::updateJimBreath() {
	m_breathDraws.clear();

	if (editorIdle()) {
		m_jimBreath = {};
		return;
	}

	// Pause / ESC menu: keep the current meter and keep drawing it; do not advance or clear.
	const bool frozen = m_state != Cave::State::Play;

	auto pushBreathDraw = [this](int cell, int frame) {
		if (frame < 0 || !inBounds(cell)) return;
		const int cx = cell % width;
		const int cy = cell / width;
		int px = cx * 32;
		int py = cy * 32;
		const auto& ent = caveEntities[cell];
		if (ent.isTransitioning()) {
			const int disp = ent.getTransitionDisplacement();
			switch (ent.getTransitionDirection()) {
			case Cave::Entity::Direction::RIGHT: px = cx * 32 + disp - 32; break;
			case Cave::Entity::Direction::LEFT:  px = cx * 32 + 32 - disp; break;
			case Cave::Entity::Direction::DOWN:  py = cy * 32 + disp - 32; break;
			case Cave::Entity::Direction::UP:    py = cy * 32 + 32 - disp; break;
			default: break;
			}
		}
		m_breathDraws.push_back(WaterDraw{
			static_cast<float>(px), static_cast<float>(py), frame });
	};

	const int jim = m_jimIndex;
	if (inBounds(jim) && (Cave::Entity::isPlayer(getEntityType(jim))
		|| Cave::Entity::isJimlinShip(getEntityType(jim))
		|| Cave::Entity::isJimlinShipVariant(getEntityType(jim)))) {
		// Ruby invincibility / Lapis water-breathing cancel drowning and clear the meter.
		if (isJimInvincible(jim) || isJimLapisBreath(jim)) {
			m_jimBreath = {};
		}
		else if (!frozen && advanceBreathMeter(m_jimBreath, isJimBreathable(jim))) {
			killPlayerAt(jim);
			return;
		}
		pushBreathDraw(jim, m_jimBreath.drawFrame);
	}
	else if (!frozen) {
		m_jimBreath = {};
	}

	const int cellCount = width * height;
	for (int i = 0; i < cellCount; ++i) {
		const Cave::Entity::Type type = getEntityType(i);
		const bool jimlin = Cave::Entity::isJimlin(type);
		const bool ship = Cave::Entity::isActiveJimlinShip(type);
		const bool pet = type == Cave::Entity::Type::Pet;
		if (!jimlin && !ship && !pet) continue;
		// Jim piloting a ship already uses m_jimBreath above.
		if (ship && i == jim) continue;

		BreathMeter& meter = breathMeterForJimlin(i);
		if (!frozen && advanceBreathMeter(meter, isJimBreathable(i))) {
			createExplosion(i);
			continue;
		}
		pushBreathDraw(i, meter.drawFrame);
	}
}

void Cave::Map::updateJim(const int& index) {
	noteJimMoved(index);
	const int pid = caveEntities[index].spawnCredit;
	const Net::PlayerInput in = m_game->mpInput(pid);
	if (in.selfDestruct || m_game->getTime() <= 0) {
		killPlayerAt(index);
		return;
	}
	updateEntityAnimation(index);

	if (pid >= 0 && pid < Net::MaxPlayers && m_playerPyrobeShootWait[static_cast<size_t>(pid)] > 0)
		m_playerPyrobeShootWait[static_cast<size_t>(pid)]--;

	if (!isJimHazardImmune(index) && isAdjacentTo(index, Cave::Entity::Type::Lava)) {
		killPlayerAt(index);
		return;
	}

	// Max snow freeze: immobilized with full overlay until the lock expires.
	if (isJimFreezeLocked()) {
		updateJimIdle(index);
		return;
	}

	const bool collect = in.collect;
	Cave::Entity::Direction moveDir = Cave::Entity::Direction::NO_DIRECTION;
	if (in.up)
		moveDir = Cave::Entity::Direction::UP;
	else if (in.down)
		moveDir = Cave::Entity::Direction::DOWN;
	else if (in.right)
		moveDir = Cave::Entity::Direction::RIGHT;
	else if (in.left)
		moveDir = Cave::Entity::Direction::LEFT;

	if (isJimParasiteInfested(index) && moveDir != Cave::Entity::Direction::NO_DIRECTION) {
		switch (moveDir) {
		case Cave::Entity::Direction::UP:    moveDir = Cave::Entity::Direction::DOWN; break;
		case Cave::Entity::Direction::DOWN:  moveDir = Cave::Entity::Direction::UP; break;
		case Cave::Entity::Direction::LEFT:  moveDir = Cave::Entity::Direction::RIGHT; break;
		case Cave::Entity::Direction::RIGHT: moveDir = Cave::Entity::Direction::LEFT; break;
		default: break;
		}
	}

	if (isJimPyrobe(index) && collect && moveDir != Cave::Entity::Direction::NO_DIRECTION) {
		const int inFront = getIndex(index, moveDir);
		const bool gateAhead = inFront != OUT_OF_BOUNDS_INDEX
			&& getEntityType(inFront) == Cave::Entity::Type::Gate;
		const bool lockAhead = inFront != OUT_OF_BOUNDS_INDEX
			&& getEntityType(inFront) == Cave::Entity::Type::Lock
			&& m_keysCarried > 0;
		if (!gateAhead && !lockAhead) {
			tryJimShootFireball(index, moveDir);
			updateJimIdle(index);
			return;
		}
	}

	bool comboActive = false;
	if (collect && moveDir != Cave::Entity::Direction::NO_DIRECTION) {
		const int inFront = getIndex(index, moveDir);
		if (inFront != OUT_OF_BOUNDS_INDEX) {
			const Cave::Entity::Type ahead = getEntityType(inFront);
			comboActive = ahead == Cave::Entity::Type::Gate
				|| (ahead == Cave::Entity::Type::Lock && m_keysCarried > 0);
		}
	}
	if (!comboActive) {
		if (pid >= 0 && pid < Net::MaxPlayers) m_playerGateCombo[static_cast<size_t>(pid)] = false;
		m_jimGateComboHeld = false;
	}

	if (m_game->isFreeCamera()) {
		updateJimIdle(index);
		return;
	}

	if (moveDir == Cave::Entity::Direction::UP) {
		updateJimMovement(index, Cave::Entity::Facing::NEUTRAL, Cave::Entity::Direction::UP, Cave::Entity::Trait::WarpableUp);
	}
	else if (moveDir == Cave::Entity::Direction::DOWN) {
		updateJimMovement(index, Cave::Entity::Facing::NEUTRAL, Cave::Entity::Direction::DOWN, Cave::Entity::Trait::WarpableDown);
	}
	else if (moveDir == Cave::Entity::Direction::RIGHT) {
		updateJimMovement(index, Cave::Entity::Facing::RIGHT, Cave::Entity::Direction::RIGHT, Cave::Entity::Trait::WarpableRight);
	}
	else if (moveDir == Cave::Entity::Direction::LEFT) {
		updateJimMovement(index, Cave::Entity::Facing::LEFT, Cave::Entity::Direction::LEFT, Cave::Entity::Trait::WarpableLeft);
	}
	else {
		updateJimIdle(index);
	}
}

void Cave::Map::updateJimIdle(const int& index) {
	if (getEntityAnimation(index) == Cave::Entity::Jim::idleAnimation()) {
		if (Utils::randomInteger(0, 63) == 0) setEntityAnimation(index, Cave::Entity::Jim::blinkAnimation());
	}
	else if (getEntityAnimation(index) == Cave::Entity::Jim::blinkAnimation()) {
		if (caveEntities[index].animationLoopCompleted()) setEntityAnimation(index, Cave::Entity::Jim::idleAnimation());
	}
	else {
		setEntityAnimation(index, Cave::Entity::Jim::idleAnimation());
	}

	setEntityFacing(index, Cave::Entity::Facing::NEUTRAL);
}

void Cave::Map::updateJimMovement(const int& index, const Cave::Entity::Facing& facing, const Cave::Entity::Direction& direction, const Cave::Entity::Trait& warpTrait) {
	bool collectMode = m_game->mpInput(caveEntities[index].spawnCredit).collect;
	int inFront = getIndex(index, direction);

	if (inFront == OUT_OF_BOUNDS_INDEX) {
		updateJimFacing(index, inFront, collectMode, facing);
		handleJimBorderWrap(index, inFront, collectMode, facing, direction);
		return;
	}

	if (handleJimComplete(index, inFront)) return;

	updateJimFacing(index, inFront, collectMode, facing);

	if (handleJimBorderWrap(index, inFront, collectMode, facing, direction)) return;

	if (handleJimTubeWarp(index, inFront, collectMode, direction, warpTrait)) return;

	if (handleJimPortal(index, inFront, direction)) return;

	if (handleJimPushDetonator(index, inFront)) return;

	if (handleJimPushVaultButton(index, inFront)) return;

	if (handleJimPushSingerBlock(index, inFront)) return;

	if (handleJimUseLock(index, inFront, collectMode)) return;

	if (handleJimUseGate(index, inFront, collectMode)) return;

	if (handleJimEnterShip(index, inFront, collectMode)) return;

	if (handleJimPush(index, inFront, collectMode, direction)) return;

	if (handleJimDigGravel(index, inFront, facing, direction, collectMode)) return;

	if (handleJimTraverse(index, inFront, collectMode, facing, direction)) return;
}

bool Cave::Map::handleJimDigGravel(const int& index, const int& inFront, const Cave::Entity::Facing& facing, const Cave::Entity::Direction& direction, bool collectMode) {
	if (getEntityType(inFront) != Cave::Entity::Type::Gravel) return false;
	using G = Cave::Entity::Gravel;
	(facing == Cave::Entity::Facing::NEUTRAL) ? setJimMoveAmination(index) : setJimPushAmination(index);
	if (caveEntities[index].isTransitioning()) return true;
	if (fallableReservingCell(inFront) != OUT_OF_BOUNDS_INDEX) return true;

	int& progress = caveEntities[inFront].extra;
	if (progress < G::DIG_TICKS)
		progress++;
	if (progress < G::DIG_TICKS) return true;

	m_traversingDirt = true;
	if (collectMode) {
		// Space dig: clear in place like dirt ? Jim stays put (last overlay frame next tick).
		m_gravelClearPending.push_back(inFront);
		return true;
	}

	// Walk dig: step into the cell like dirt.
	setJimMoveAmination(index);
	if (moveEntity(index, direction, digSlideInc(inFront))) {
		noteJimMoved(inFront);
		m_jimMovedThisTick = true;
	}
	return true;
}

bool Cave::Map::handleJimBorderWrap(const int& index, const int& inFront, const bool& collectMode, const Cave::Entity::Facing& facing, const Cave::Entity::Direction& direction) {
	const bool leavingMap = (inFront == OUT_OF_BOUNDS_INDEX);
	auto blocked = [&]() {
		(facing == Cave::Entity::Facing::NEUTRAL) ? setJimMoveAmination(index) : setJimPushAmination(index);
		return leavingMap;
	};

	if (leavingMap) {
		if (!isOutwardBorderCell(index, direction)) return true;
		const int across = getWrappedIndex(index, direction);
		if (across == OUT_OF_BOUNDS_INDEX || across == index) return blocked();
		if (tryJimWrapPush(index, across, getIndex(across, direction), collectMode, direction, true))
			return true;
		if (!isBorderOpening(across)) return blocked();
		if (collectMode) {
			setJimMoveAmination(index);
			return true;
		}
		return tryJimWrapWalk(index, across, direction, true) ? true : blocked();
	}

	if (isOutwardBorderCell(inFront, direction)
		&& (hasTrait(Cave::Entity::Trait::Pushable, inFront) || isHiveBubbled(inFront))) {
		const int across = getWrappedIndex(inFront, direction);
		if (tryJimWrapPush(index, inFront, across, collectMode, direction, false))
			return true;
		return false;
	}

	return false;
}

bool Cave::Map::tryJimWrapPush(const int& index, const int& pushed, const int& dest, const bool& collectMode, const Cave::Entity::Direction& direction, bool snapCamera) {
	if (!hasTrait(Cave::Entity::Trait::Pushable, pushed) && !isHiveBubbled(pushed)) return false;
	if ((direction == Cave::Entity::Direction::UP || direction == Cave::Entity::Direction::DOWN)
		&& getEntityType(pushed) != Cave::Entity::Type::Fan) {
		return false;
	}
	if (!inBounds(dest) || dest == index || dest == pushed) return false;
	if (getEntityTransitioning(index) || getEntityTransitioning(pushed) || getEntityTransitioning(dest))
		return false;
	if (!hasTrait(Cave::Entity::Trait::Empty, dest) && !isBorderOpening(dest)) {
		if (collectMode) {
			setJimMoveAmination(index);
			return true;
		}
		return false;
	}
	if (hasTrait(Cave::Entity::Trait::Collectable, dest))
		applyJimWrapLandingEffects(dest);
	m_game->inputSystem.increasePushTimer();
	const unsigned int pushInterval = Cave::Entity::isActiveJimlinShip(getEntityType(index)) ? 2u : 8u;
	const bool canPush = m_game->isMultiplayer() || m_game->inputSystem.registerPush(pushInterval);
	if (canPush && pushEntityTo(index, pushed, dest, direction)) {
		noteJimMoved(pushed);
		m_jimMovedThisTick = true;
		if (snapCamera) m_snapCameraToJim = true;
		m_game->soundManager.play(Sound::Effect::Drop);
		notifyFusion5Stimulus(pushed);
		return true;
	}
	return true;
}

bool Cave::Map::tryJimWrapWalk(const int& index, const int& dest, const Cave::Entity::Direction& direction, bool snapCamera) {
	if (!isBorderOpening(dest) || dest == index) return false;
	if (fallableReservingCell(dest) != OUT_OF_BOUNDS_INDEX) return false;
	if (getEntityTransitioning(index) || getEntityTransitioning(dest)) return false;
	const bool inShip = Cave::Entity::isActiveJimlinShip(getEntityType(index));
	if (inShip && (hasTrait(Cave::Entity::Trait::Collectable, dest)
		|| getEntityType(dest) == Cave::Entity::Type::Ruby
		|| getEntityType(dest) == Cave::Entity::Type::Pyrobe
		|| Cave::Entity::isBonusCollectible(getEntityType(dest))))
		return false;
	const bool intoFire = getEntityType(dest) == Cave::Entity::Type::Fire;
	const bool intoPyrobe = getEntityType(dest) == Cave::Entity::Type::Pyrobe;
	applyJimWrapLandingEffects(dest);
	setJimMoveAmination(index);
	if (!moveEntityTo(index, dest, direction, digSlideInc(dest))) return false;
	noteJimMoved(dest);
	m_jimMovedThisTick = true;
	if (snapCamera) m_snapCameraToJim = true;
	if (intoPyrobe) {
		grantPyrobe(dest);
		m_game->soundManager.play(Sound::Effect::Collect);
	}
	if (intoFire && !isJimHazardImmune(dest))
		killPlayerAt(dest);
	return true;
}

void Cave::Map::applyJimWrapLandingEffects(const int& dest) {
	const Cave::Entity::Type destType = getEntityType(dest);
	if (hasTrait(Cave::Entity::Trait::Collectable, dest)) {
		m_game->soundManager.play(Sound::Effect::Collect);
		m_game->sendSignal(GameSignal::CollectDiamond);
		notifyFusion5Stimulus(dest);
	}
	else if (Cave::Entity::isBonusCollectible(destType)) {
		collectBonusGem(destType, dest);
	}
	else if (Cave::Entity::isDirtLike(destType)) {
		m_traversingDirt = true;
	}
}

void Cave::Map::updateJimFacing(const int& index, const int& inFront, const bool& collectMode, const Cave::Entity::Facing& facing) {
	Cave::Entity::Facing oldFacing = getEntityFacing(index);
	Cave::Entity::Facing newFacing = (facing == Cave::Entity::Facing::NEUTRAL) ? ((oldFacing == Cave::Entity::Facing::NEUTRAL) ? Cave::Entity::Facing::RIGHT : oldFacing) : facing;
	setEntityFacing(index, newFacing);
}


bool Cave::Map::handleJimTraverse(const int& index, const int& inFront, const bool& collectMode, const Cave::Entity::Facing& facing, const Cave::Entity::Direction& direction) {
	if (!Cave::Entity::isActiveJimlinShip(getEntityType(index))
		&& isJimInvincible(index) && isRubyPrey(inFront) && !getEntityTransitioning(inFront)) {
		setEntity(inFront, Cave::Entity::Space());
		m_game->soundManager.play(Sound::Effect::Drop);
	}
	if (!hasTrait(Cave::Entity::Trait::Traversable, inFront)) {
		(facing == Cave::Entity::Facing::NEUTRAL) ? setJimMoveAmination(index) : setJimPushAmination(index);
		return false;
	}
	if (fallableReservingCell(inFront) != OUT_OF_BOUNDS_INDEX) {
		(facing == Cave::Entity::Facing::NEUTRAL) ? setJimMoveAmination(index) : setJimPushAmination(index);
		return true;
	}
	const bool inShip = Cave::Entity::isActiveJimlinShip(getEntityType(index));
	bool collectable = hasTrait(Cave::Entity::Trait::Collectable, inFront);
	bool hollow = getEntityType(inFront) == Cave::Entity::Type::HollowDiamond;
	bool timeBomb = getEntityType(inFront) == Cave::Entity::Type::TimeBomb;
	bool key = getEntityType(inFront) == Cave::Entity::Type::Key;
	bool landmine = getEntityType(inFront) == Cave::Entity::Type::Landmine;
	bool buildit = getEntityType(inFront) == Cave::Entity::Type::Buildit;
	bool macowEgg = getEntityType(inFront) == Cave::Entity::Type::MacowEgg;
	bool macowCooked = getEntityType(inFront) == Cave::Entity::Type::MacowEggCooked;
	bool trapEmpty = getEntityType(inFront) == Cave::Entity::Type::TrapEmpty;
	bool trapFull = getEntityType(inFront) == Cave::Entity::Type::TrapFull;
	bool pet = getEntityType(inFront) == Cave::Entity::Type::Pet;
	// Buildit / Pet are space-click only ? walking into them does nothing.
	if (!collectMode && (buildit || pet)) {
		(facing == Cave::Entity::Facing::NEUTRAL) ? setJimMoveAmination(index) : setJimPushAmination(index);
		return true;
	}
	const Cave::Map::FullTrapPayload trapPayload = trapFull
		? Cave::Map::FullTrapPayload{
			caveEntities[inFront].spawnCredit,
			caveEntities[inFront].extra,
			caveEntities[inFront].direction }
		: Cave::Map::FullTrapPayload{};
	bool ruby = getEntityType(inFront) == Cave::Entity::Type::Ruby;
	bool pyrobe = getEntityType(inFront) == Cave::Entity::Type::Pyrobe;
	const Cave::Entity::Type frontType = getEntityType(inFront);
	const bool bonusGem = Cave::Entity::isBonusCollectible(frontType);
	if (inShip && (collectable || ruby || pyrobe || bonusGem || hollow || timeBomb || key || landmine || buildit
		|| macowEgg || macowCooked || trapEmpty || trapFull || pet)) {
		return true;
	}
	setJimMoveAmination(index);
	bool digging = Cave::Entity::isDirtLike(frontType);
	const bool diggingMagma = frontType == Cave::Entity::Type::Magma;
	const bool diggingSnow = frontType == Cave::Entity::Type::Snow;
	const bool intoFire = frontType == Cave::Entity::Type::Fire;
	if (collectMode) {
		if (!getEntityTransitioning(inFront)) {
			if (collectable) {
				m_game->soundManager.play(Sound::Effect::Collect);
				m_game->sendSignal(GameSignal::CollectDiamond);
				notifyFusion5Stimulus(inFront);
			}
			else if (ruby) {
				const int pid = caveEntities[index].spawnCredit;
				m_jimInvincibleFrames = Cave::Entity::Ruby::INVINCIBLE_FRAMES;
				if (pid >= 0 && pid < Net::MaxPlayers)
					m_playerInvincible[static_cast<size_t>(pid)] = Cave::Entity::Ruby::INVINCIBLE_FRAMES;
				m_game->soundManager.play(Sound::Effect::Collect);
				m_game->sendSignal(GameSignal::CollectRuby);
			}
			else if (pyrobe) {
				grantPyrobe(index);
				m_game->soundManager.play(Sound::Effect::Collect);
			}
			else if (bonusGem) {
				const Cave::Entity::Type gemType = getEntityType(inFront);
				setEntity(inFront, Cave::Entity::Space());
				collectBonusGem(gemType, inFront);
				return true;
			}
			else if (hollow) {
				m_hollowCarried++;
				noteInventoryCollect(Cave::Entity::Type::HollowDiamond);
				m_game->soundManager.play(Sound::Effect::Collect);
				notifyFusion5Stimulus(inFront);
			}
			else if (timeBomb) {
				m_timeBombsCarried++;
				noteInventoryCollect(Cave::Entity::Type::TimeBomb);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (key) {
				m_keysCarried++;
				noteInventoryCollect(Cave::Entity::Type::Key);
				m_game->soundManager.play(Sound::Effect::Collect);
			}
			else if (landmine) {
				m_landminesCarried++;
				noteInventoryCollect(Cave::Entity::Type::Landmine);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (buildit) {
				m_builditsCarried++;
				noteInventoryCollectBuildit(Cave::Entity::Buildit::variantOf(caveEntities[inFront]));
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (macowEgg) {
				m_macowEggsCarried++;
				noteInventoryCollect(Cave::Entity::Type::MacowEgg);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (macowCooked) {
				m_macowCookedEggsCarried++;
				noteInventoryCollect(Cave::Entity::Type::MacowEggCooked);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (trapEmpty) {
				m_emptyTrapsCarried++;
				noteInventoryCollect(Cave::Entity::Type::TrapEmpty);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (trapFull) {
				m_fullTrapsCarried.push_back(trapPayload);
				noteInventoryCollectTrap(trapPayload);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (pet) {
				noteInventoryCollectPet(caveEntities[inFront].spawnCredit);
				m_game->soundManager.play(Sound::Effect::Drop);
			}
			else if (digging) {
				m_traversingDirt = true;
				if (diggingMagma)
					noteJimMagmaDig();
				if (diggingSnow)
					noteJimSnowDig();
			}
			// Open flipflop is traversable, but space never digs or covers it.
			else if (frontType == Cave::Entity::Type::Flipflop) {
				return true;
			}
			else if (tryPlaceSelectedInventory(inFront)) {
				return true;
			}
			// Spacebar collect digs dirt / clears empties ? never erase bare water
			// or surface elixir (body elixir is not Empty, so it never reaches here).
			else if (getEntityType(inFront) == Cave::Entity::Type::Water
				|| (getEntityType(inFront) == Cave::Entity::Type::Elixir
					&& isElixirSurface(inFront))) {
				return true;
			}
			// Nebula / regenerating nebula: empty for 1s, then play regen strip.
			if (frontType == Cave::Entity::Type::Nebula
				|| frontType == Cave::Entity::Type::NebulaRegen) {
				setEntity(inFront, Cave::Entity::Space());
				scheduleNebulaRegen(inFront);
			}
			else
				setEntity(inFront, Cave::Entity::Space());
		}
		return true;
	}
	if (moveEntity(index, direction, digSlideInc(inFront))) {
		noteJimMoved(inFront);
		m_jimMovedThisTick = true;
		if (collectable) {
			m_game->soundManager.play(Sound::Effect::Collect);
			m_game->sendSignal(GameSignal::CollectDiamond);
			notifyFusion5Stimulus(inFront);
		}
		else if (ruby) {
			const int pid = caveEntities[index].spawnCredit;
			m_jimInvincibleFrames = Cave::Entity::Ruby::INVINCIBLE_FRAMES;
			if (pid >= 0 && pid < Net::MaxPlayers)
				m_playerInvincible[static_cast<size_t>(pid)] = Cave::Entity::Ruby::INVINCIBLE_FRAMES;
			m_game->soundManager.play(Sound::Effect::Collect);
			m_game->sendSignal(GameSignal::CollectRuby);
		}
		else if (pyrobe) {
			grantPyrobe(inFront);
			m_game->soundManager.play(Sound::Effect::Collect);
		}
		else if (bonusGem) {
			collectBonusGem(frontType, inFront);
		}
		else if (hollow) {
			m_hollowCarried++;
			noteInventoryCollect(Cave::Entity::Type::HollowDiamond);
			m_game->soundManager.play(Sound::Effect::Collect);
			notifyFusion5Stimulus(inFront);
		}
		else if (timeBomb) {
			m_timeBombsCarried++;
			noteInventoryCollect(Cave::Entity::Type::TimeBomb);
			m_game->soundManager.play(Sound::Effect::Drop);
		}
		else if (key) {
			m_keysCarried++;
			noteInventoryCollect(Cave::Entity::Type::Key);
			m_game->soundManager.play(Sound::Effect::Collect);
		}
		else if (landmine) {
			m_landminesCarried++;
			noteInventoryCollect(Cave::Entity::Type::Landmine);
			m_game->soundManager.play(Sound::Effect::Drop);
		}
		else if (macowEgg) {
			m_macowEggsCarried++;
			noteInventoryCollect(Cave::Entity::Type::MacowEgg);
			m_game->soundManager.play(Sound::Effect::Drop);
		}
		else if (macowCooked) {
			m_macowCookedEggsCarried++;
			noteInventoryCollect(Cave::Entity::Type::MacowEggCooked);
			m_game->soundManager.play(Sound::Effect::Drop);
		}
		else if (trapEmpty) {
			m_emptyTrapsCarried++;
			noteInventoryCollect(Cave::Entity::Type::TrapEmpty);
			m_game->soundManager.play(Sound::Effect::Drop);
		}
		else if (trapFull) {
			m_fullTrapsCarried.push_back(trapPayload);
			noteInventoryCollectTrap(trapPayload);
			// Keep the contained monster glued under the cage while it slides under Jim.
			const size_t n = static_cast<size_t>(width * height);
			if (m_trapSlideUnder.size() != n)
				m_trapSlideUnder.assign(n, FullTrapPayload{});
			if (inFront >= 0 && static_cast<size_t>(inFront) < n)
				m_trapSlideUnder[static_cast<size_t>(inFront)] = trapPayload;
			m_game->soundManager.play(Sound::Effect::Drop);
		}
		else if (digging) {
			m_traversingDirt = true;
			// Into-slide onto magma/snow advances overheat/freeze every render frame.
			// Jim occupies the cell ? 1s empty delay starts once he leaves.
			if (frontType == Cave::Entity::Type::Nebula
				|| frontType == Cave::Entity::Type::NebulaRegen)
				scheduleNebulaRegen(inFront);
		}
		if (intoFire && !isJimHazardImmune(inFront))
			killPlayerAt(inFront);
		return true;
	}
	return false;
}

void Cave::Map::scheduleNebulaRegen(const int& cell) {
	if (!inBounds(cell)) return;
	if (m_nebulaRegenPending.size() != static_cast<size_t>(width * height))
		m_nebulaRegenPending.assign(static_cast<size_t>(width * height), 0);
	m_nebulaRegenPending[static_cast<size_t>(cell)] = Cave::Entity::NebulaRegen::DELAY_TICKS;
}

void Cave::Map::updateNebulaRegenPending() {
	if (m_nebulaRegenPending.empty()) return;
	if (m_nebulaRegenPending.size() != static_cast<size_t>(width * height)) {
		m_nebulaRegenPending.clear();
		return;
	}
	for (int cell = 0; cell < width * height; ++cell) {
		int& delay = m_nebulaRegenPending[static_cast<size_t>(cell)];
		if (delay <= 0) continue;
		// Delay only while the cell stays empty (walk-dig waits for Jim to leave).
		if (getEntityType(cell) != Cave::Entity::Type::Space) continue;
		delay--;
		if (delay > 0) continue;
		delay = 0;
		setEntity(cell, Cave::Entity::NebulaRegen());
	}
}

void Cave::Map::grantPyrobe(const int& jimIndex) {
	m_jimPyrobeFrames = Cave::Entity::Pyrobe::ABILITY_FRAMES;
	if (!inBounds(jimIndex)) return;
	const int pid = caveEntities[jimIndex].spawnCredit;
	if (pid >= 0 && pid < Net::MaxPlayers)
		m_playerPyrobe[static_cast<size_t>(pid)] = Cave::Entity::Pyrobe::ABILITY_FRAMES;
}

void Cave::Map::grantLapis(const int& jimIndex) {
	m_jimLapisFrames = Cave::Entity::Lapis::BREATH_FRAMES;
	m_jimBreath = {};
	if (!inBounds(jimIndex)) return;
	const int pid = caveEntities[jimIndex].spawnCredit;
	if (pid >= 0 && pid < Net::MaxPlayers)
		m_playerLapis[static_cast<size_t>(pid)] = Cave::Entity::Lapis::BREATH_FRAMES;
}

void Cave::Map::collectBonusGem(Cave::Entity::Type type, const int& cell) {
	if (!Cave::Entity::isBonusCollectible(type)) return;
	m_game->soundManager.play(Sound::Effect::Collect);
	if (type == Cave::Entity::Type::Spinel) {
		if (inBounds(cell))
			m_spinelsTaken.insert(cell);
		m_game->addLives(1);
		m_game->soundManager.play(Sound::Effect::Yahoo);
		return;
	}
	if (type == Cave::Entity::Type::Hourglass) {
		m_game->addTimeSeconds(10);
		return;
	}
	if (type == Cave::Entity::Type::Emerald) {
		saveEmeraldCheckpoint(cell);
		return;
	}
	if (type == Cave::Entity::Type::Lapis) {
		const int jim = inBounds(m_jimIndex) ? m_jimIndex : cell;
		grantLapis(jim);
	}
}

void Cave::Map::syncSpinelPersistence(int fileIndex, int caveNumber) {
	const int key = fileIndex * 100000 + caveNumber;
	if (key != m_spinelPersistKey) {
		m_spinelPersistKey = key;
		m_spinelsTaken.clear();
	}
}

void Cave::Map::purgeCollectedSpinels() {
	for (int cell : m_spinelsTaken) {
		if (!inBounds(cell)) continue;
		if (getEntityType(cell) != Cave::Entity::Type::Spinel) continue;
		setEntity(cell, Cave::Entity::Space());
	}
}

void Cave::Map::saveEmeraldCheckpoint(const int& cell) {
	EmeraldCheckpoint snap;
	snap.active = true;
	snap.respawnIndex = cell;
	snap.entities = caveEntities;
	snap.coveredGate = m_coveredGate;
	snap.waterUnder = m_waterUnder;
	snap.elixirSurfaceUnder = m_elixirSurfaceUnder;
	snap.cosmicUnder = m_cosmicUnder;
	snap.cosmicOver = m_cosmicOver;
	snap.soulBulletUnder = m_soulBulletUnder;
	snap.inventoryOrder = m_inventoryOrder;
	snap.inventorySelected = m_inventorySelected;
	snap.hollowCarried = m_hollowCarried;
	snap.timeBombsCarried = m_timeBombsCarried;
	snap.landminesCarried = m_landminesCarried;
	snap.builditsCarried = m_builditsCarried;
	snap.keysCarried = m_keysCarried;
	snap.macowEggsCarried = m_macowEggsCarried;
	snap.macowCookedEggsCarried = m_macowCookedEggsCarried;
	snap.emptyTrapsCarried = m_emptyTrapsCarried;
	snap.fullTrapsCarried = m_fullTrapsCarried;
	snap.jimInvincibleFrames = m_jimInvincibleFrames;
	snap.jimPyrobeFrames = m_jimPyrobeFrames;
	snap.jimLapisFrames = m_jimLapisFrames;
	snap.jimParasiteFrames = m_jimParasiteFrames;
	snap.jimMagmaHeat = m_jimMagmaHeat;
	snap.jimFreezeCold = m_jimFreezeCold;
	snap.jimBreath = m_jimBreath;
	snap.magicWallStarted = m_magicWallStarted;
	snap.magicWallTimer = m_magicWallTimer;
	snap.amoebaGrowthCount = m_amoebaGrowthCount;
	snap.detonatorTriggered = m_detonatorTriggered;
	snap.quotaReached = m_quotaReached;
	snap.collected = m_game->getCollected();
	snap.score = m_game->getScore();
	snap.timeTicks = m_game->getTimeTicks();

	// Ensure Jim sits on the emerald cell in the snapshot (collect-in-place or walk-on).
	if (inBounds(cell)) {
		const int jimNow = m_jimIndex;
		Cave::Entity::Facing facing = Cave::Entity::Facing::RIGHT;
		int spawnCredit = 0;
		if (inBounds(jimNow) && getEntityType(jimNow) == Cave::Entity::Type::Jim) {
			facing = getEntityFacing(jimNow);
			spawnCredit = caveEntities[jimNow].spawnCredit;
			if (jimNow != cell)
				snap.entities[static_cast<size_t>(jimNow)] = Cave::Entity::Space();
		}
		snap.jimFacing = facing;
		snap.entities[static_cast<size_t>(cell)] = Cave::Entity::Jim();
		snap.entities[static_cast<size_t>(cell)].facing = facing;
		snap.entities[static_cast<size_t>(cell)].spawnCredit = spawnCredit;
		snap.entities[static_cast<size_t>(cell)].clearTransition();
	}

	m_emeraldCheckpoint = std::move(snap);
}

bool Cave::Map::applyEmeraldCheckpointReload() {
	if (!m_emeraldCheckpoint.active) return false;
	// Copy ? keep the latest checkpoint armed for subsequent deaths.
	const EmeraldCheckpoint snap = m_emeraldCheckpoint;

	caveEntities = snap.entities;
	m_coveredGate = snap.coveredGate;
	m_waterUnder = snap.waterUnder;
	m_elixirSurfaceUnder = snap.elixirSurfaceUnder;
	m_cosmicUnder = snap.cosmicUnder;
	m_cosmicOver = snap.cosmicOver;
	m_soulBulletUnder = snap.soulBulletUnder;
	m_inventoryOrder = snap.inventoryOrder;
	// Pets never survive death — drop them even when an emerald checkpoint restores
	// the rest of the inventory.
	m_inventoryOrder.erase(
		std::remove_if(m_inventoryOrder.begin(), m_inventoryOrder.end(),
			[](const InventorySlot& s) {
				return s.type == Cave::Entity::Type::Pet;
			}),
		m_inventoryOrder.end());
	m_inventorySelected = snap.inventorySelected;
	if (m_inventoryOrder.empty())
		m_inventorySelected = 0;
	else
		m_inventorySelected = std::clamp(
			m_inventorySelected, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
	m_hollowCarried = snap.hollowCarried;
	m_timeBombsCarried = snap.timeBombsCarried;
	m_landminesCarried = snap.landminesCarried;
	m_builditsCarried = snap.builditsCarried;
	m_keysCarried = snap.keysCarried;
	m_macowEggsCarried = snap.macowEggsCarried;
	m_macowCookedEggsCarried = snap.macowCookedEggsCarried;
	m_emptyTrapsCarried = snap.emptyTrapsCarried;
	m_fullTrapsCarried = snap.fullTrapsCarried;
	m_trapSlideUnder.clear();
	m_jimInvincibleFrames = snap.jimInvincibleFrames;
	m_jimPyrobeFrames = snap.jimPyrobeFrames;
	m_jimLapisFrames = snap.jimLapisFrames;
	m_jimParasiteFrames = snap.jimParasiteFrames;
	m_jimParasiteOverlayFrame = -1;
	m_jimMagmaHeat = snap.jimMagmaHeat;
	m_jimMagmaForcedHeatFrames = 0;
	m_jimMagmaFireDrawFrame = -1;
	m_jimFreezeCold = snap.jimFreezeCold;
	m_jimFreezeForcedFrames = 0;
	m_jimFreezeLockFrames = 0;
	m_jimFreezeDrawFrame = -1;
	m_jimBreath = snap.jimBreath;
	m_magicWallStarted = snap.magicWallStarted;
	m_magicWallTimer = snap.magicWallTimer;
	m_amoebaGrowthCount = snap.amoebaGrowthCount;
	m_detonatorTriggered = snap.detonatorTriggered;
	m_quotaReached = snap.quotaReached;

	const int cell = snap.respawnIndex;
	if (inBounds(cell)) {
		if (getEntityType(cell) != Cave::Entity::Type::Jim) {
			caveEntities[static_cast<size_t>(cell)] = Cave::Entity::Jim();
			caveEntities[static_cast<size_t>(cell)].facing = snap.jimFacing;
		}
		m_jimIndex = cell;
		caveEntities[static_cast<size_t>(cell)].clearTransition();
		setEntityFalling(cell, false);
		const int pid = caveEntities[static_cast<size_t>(cell)].spawnCredit;
		if (pid >= 0 && pid < Net::MaxPlayers) {
			m_playerInvincible[static_cast<size_t>(pid)] = m_jimInvincibleFrames;
			m_playerPyrobe[static_cast<size_t>(pid)] = m_jimPyrobeFrames;
			m_playerLapis[static_cast<size_t>(pid)] = m_jimLapisFrames;
		}
	}

	// CaveLoad already wiped collected/time ? restore progress from the emerald snap.
	m_game->setCollected(snap.collected);
	m_game->setScore(snap.score);
	m_game->setTimeTicks(snap.timeTicks);
	// Spinels taken after the emerald (or earlier) must stay gone ? lives already granted.
	purgeCollectedSpinels();
	m_agentAggroIndices.clear();
	m_quasarBeamSoundIndices.clear();
	m_sentinelPulseSoundIndices.clear();
	m_puppeteerPossessSoundIndices.clear();
	m_game->soundManager.fadeOut(Sound::Effect::Agent);
	m_game->soundManager.fadeOut(Sound::Effect::Puppeteer);
	m_game->soundManager.fadeOut(Sound::Effect::Quasar);
	m_game->soundManager.fadeOut(Sound::Effect::Sentinel);

	// Same uncover animation as a normal cave reload, but Jim is already at the checkpoint.
	m_loadRate = CAVE_LOAD_RATE;
	m_loaded.assign(static_cast<size_t>(width * height), false);
	m_state = Cave::State::Load;
	m_emeraldSkipIntro = true;
	m_cameraStartOverride = inBounds(cell) ? cell : OUT_OF_BOUNDS_INDEX;
	m_snapCameraToJim = false;
	m_jimMovedThisTick = false;
	m_introDelayOccurred = false;
	return true;
}

void Cave::Map::notifyPlayerKilled() {
	// Always Fail ? End cover ? CaveLoad (life--). Emerald restore happens on reload.
	m_game->sendSignal(GameSignal::CaveFail);
	m_state = Cave::State::Fail;
}

bool Cave::Map::tryJimShootFireball(const int& index, const Cave::Entity::Direction& direction) {
	if (!isJimPyrobe(index)) return false;
	if (direction == Cave::Entity::Direction::NO_DIRECTION) return false;
	if (getEntityTransitioning(index)) return false;

	const int pid = caveEntities[index].spawnCredit;
	const int slot = (pid >= 0 && pid < Net::MaxPlayers) ? pid : 0;
	if (m_playerPyrobeShootWait[static_cast<size_t>(slot)] > 0) return false;

	const int dest = getIndex(index, direction);
	if (dest == OUT_OF_BOUNDS_INDEX) return false;
	if (getEntityType(dest) == Cave::Entity::Type::Jim) return false;
	if (getEntityTransitioning(dest)) return false;

	setEntityDirection(index, direction);
	m_playerPyrobeShootWait[static_cast<size_t>(slot)] = Cave::Entity::Pyrobe::SHOOT_COOLDOWN_TICKS;
	if (hasTrait(Cave::Entity::Trait::Empty, dest)) {
		setEntity(dest, Cave::Entity::Fireball(direction));
		m_game->soundManager.play(Sound::Effect::Drop);
		return true;
	}
	m_game->soundManager.play(Sound::Effect::Drop);
	createExplosion(dest);
	return true;
}

bool Cave::Map::handleJimPush(const int& index, const int& inFront, const bool& collectMode, const Cave::Entity::Direction& direction) {
	const int reserved = fallableReservingCell(inFront);
	if (reserved != OUT_OF_BOUNDS_INDEX) {
		if ((direction == Cave::Entity::Direction::UP || direction == Cave::Entity::Direction::DOWN)
			&& getEntityType(reserved) != Cave::Entity::Type::Fan) {
			setJimMoveAmination(index);
			return true;
		}
		if (!hasTrait(Cave::Entity::Trait::Empty, inFront, direction)) {
			if (collectMode) {
				setJimMoveAmination(index);
				return true;
			}
			setJimPushAmination(index);
			return true;
		}
		m_game->inputSystem.increasePushTimer();
		setJimPushAmination(index);
		return true;
	}
	if (!hasTrait(Cave::Entity::Trait::Pushable, inFront) && !isHiveBubbled(inFront)) {
		return false;
	}
	if ((direction == Cave::Entity::Direction::UP || direction == Cave::Entity::Direction::DOWN)
		&& getEntityType(inFront) != Cave::Entity::Type::Fan) {
		return false;
	}
	if (!hasTrait(Cave::Entity::Trait::Empty, inFront, direction)) {
		if (collectMode) {
			setJimMoveAmination(index);
			return true;
		}
		return false;
	}
	m_game->inputSystem.increasePushTimer();
	// Push pose (and parasite right-overlay) while shoving / waiting on the push timer.
	setJimPushAmination(index);
	const unsigned int pushInterval = Cave::Entity::isActiveJimlinShip(getEntityType(index)) ? 2u : 8u;
	const bool canPush = m_game->isMultiplayer() || m_game->inputSystem.registerPush(pushInterval);
	if (canPush && pushEntity(index, direction)) {
		noteJimMoved(inFront);
		m_jimMovedThisTick = true;
		m_game->soundManager.play(Sound::Effect::Drop);
		notifyFusion5Stimulus(inFront);
		return true;
	}
	return true;
}

bool Cave::Map::handleJimUseLock(const int& index, const int& inFront, const bool& collectMode) {
	if (getEntityType(inFront) != Cave::Entity::Type::Lock) return false;
	if (!collectMode) return false;
	if (m_keysCarried <= 0) return false;

	auto& lock = caveEntities[inFront];
	if (lock.spawnCredit == Cave::Entity::Lock::MODE_UNLOCKING) {
		m_jimGateComboHeld = true;
		setJimMoveAmination(index);
		return true;
	}

	if (!m_jimGateComboHeld) {
		m_keysCarried--;
		// Consume from the selected key stack if possible, else the newest key stack.
		bool consumed = false;
		if (!m_inventoryOrder.empty()) {
			const int sel = std::clamp(
				m_inventorySelected, 0, static_cast<int>(m_inventoryOrder.size()) - 1);
			InventorySlot& selected = m_inventoryOrder[static_cast<size_t>(sel)];
			if (selected.type == Cave::Entity::Type::Key && selected.count > 0) {
				selected.count--;
				consumed = true;
			}
		}
		if (!consumed) {
			for (int i = static_cast<int>(m_inventoryOrder.size()) - 1; i >= 0; --i) {
				InventorySlot& slot = m_inventoryOrder[static_cast<size_t>(i)];
				if (slot.type == Cave::Entity::Type::Key && slot.count > 0) {
					slot.count--;
					break;
				}
			}
		}
		pruneInventoryOrder();
		lock.spawnCredit = Cave::Entity::Lock::MODE_UNLOCKING;
		lock.setAnimation(Cave::Entity::Lock::unlockAnimation());
		m_game->soundManager.play(Sound::Effect::Drop);
	}
	m_jimGateComboHeld = true;
	setJimMoveAmination(index);
	return true;
}

bool Cave::Map::handleJimUseGate(const int& index, const int& inFront, const bool& collectMode) {
	if (getEntityType(inFront) != Cave::Entity::Type::Gate) return false;
	if (!collectMode) return false;
	if (!m_jimGateComboHeld) toggleGate(inFront);
	m_jimGateComboHeld = true;
	setJimMoveAmination(index);
	return true;
}

bool Cave::Map::handleJimPushDetonator(const int& index, const int& inFront) {
	switch (getEntityType(inFront)) {
	case Cave::Entity::Type::Detonator:
		setEntity(inFront, Cave::Entity::DetonatorTriggered());
		[[fallthrough]];
	case Cave::Entity::Type::DetonatorTriggered:
		[[fallthrough]];
	case Cave::Entity::Type::DetonatorUsed:
		setJimMoveAmination(index);
		return true;
	default:
		return false;
	}
}

bool Cave::Map::handleJimPushSingerBlock(const int& index, const int& inFront) {
	using B = Cave::Entity::SingerBlock;
	using S = Cave::Entity::Singer;
	if (getEntityType(inFront) != Cave::Entity::Type::SingerBlock) return false;
	if (getEntityFacing(index) == Cave::Entity::Facing::NEUTRAL)
		setJimMoveAmination(index);
	else
		setJimPushAmination(index);
	if (getEntityTransitioning(index)) return true;

	if (caveEntities[inFront].dutyTicks > 0)
		return true;

	const int blockBand = Cave::Entity::singerBand(caveEntities[inFront]);
	int singer = m_singerListenIndex;
	const bool listening = inBounds(singer)
		&& getEntityType(singer) == Cave::Entity::Type::Singer
		&& S::mode(caveEntities[singer]) == S::MODE_LISTEN;
	if (listening && Cave::Entity::singerBand(caveEntities[singer]) != blockBand) {
		const int note = B::note(caveEntities[inFront]);
		B::beginPush(caveEntities[inFront]);
		playSingerNote(note);
		return true;
	}
	if (!listening) {
		singer = nearestHeardSinger(index, blockBand);
		if (inBounds(singer))
			beginSingerListen(singer);
	}

	const int note = B::note(caveEntities[inFront]);
	B::beginPush(caveEntities[inFront]);
	playSingerNote(note);
	if (!inBounds(singer) || getEntityType(singer) != Cave::Entity::Type::Singer
		|| S::mode(caveEntities[singer]) != S::MODE_LISTEN)
		return true;
	auto& e = caveEntities[singer];
	const int want = S::noteAt(e, e.stuckTicks);
	if (note != want) {
		failSingerListen(singer);
		return true;
	}
	e.stuckTicks++;
	if (e.stuckTicks >= S::songLength(e))
		solveSinger(singer);
	return true;
}

bool Cave::Map::handleJimPushVaultButton(const int& index, const int& inFront) {
	if (getEntityType(inFront) != Cave::Entity::Type::VaultButton) return false;
	tryPressVaultButton(inFront);
	if (getEntityFacing(index) == Cave::Entity::Facing::NEUTRAL)
		setJimMoveAmination(index);
	else
		setJimPushAmination(index);
	return true;
}

bool Cave::Map::handleJimTubeWarp(const int& index, const int& inFront, const bool& collectMode, const Cave::Entity::Direction& direction, const Cave::Entity::Trait& warpTrait) {
	if (!hasTrait(warpTrait, inFront)) {
		return false;
	}
	if (!hasTrait(Cave::Entity::Trait::Empty, inFront, direction)) {
		return false;
	}

	if (collectMode) {
		setJimMoveAmination(index);
		m_game->soundManager.play(Sound::Effect::Tube);
		return true;
	}
	setJimMoveAmination(index);
	if (warpEntity(index, direction)) {
		m_cameraSpeed = 8;
		noteJimMoved(getIndex(inFront, direction));
		m_jimMovedThisTick = true;
		m_game->soundManager.play(Sound::Effect::Tube);
		notifyFusion5Stimulus(m_jimIndex);
		return true;
	}
	return false;
}

int Cave::Map::findNearestPortal(const int& from, const Cave::Entity::Direction& direction) const {
	if (from == OUT_OF_BOUNDS_INDEX || !inBounds(from)) return OUT_OF_BOUNDS_INDEX;
	const int fx = from % width;
	const int fy = from / width;
	int best = OUT_OF_BOUNDS_INDEX;
	int bestDist = 0;
	for (int i = 0; i < width * height; ++i) {
		if (i == from) continue;
		if (getEntityType(i) != Cave::Entity::Type::Portal) continue;
		const int landing = getIndex(i, direction);
		if (landing == OUT_OF_BOUNDS_INDEX || getEntityTransitioning(landing)) continue;
		if (!hasTrait(Cave::Entity::Trait::Empty, landing)) continue;
		const int dx = (i % width) - fx;
		const int dy = (i / width) - fy;
		const int dist = dx * dx + dy * dy;
		if (best == OUT_OF_BOUNDS_INDEX || dist < bestDist) {
			best = i;
			bestDist = dist;
		}
	}
	return best;
}

int Cave::Map::findLinkedPortal(const int& from, const Cave::Entity::Direction& direction) const {
	if (from == OUT_OF_BOUNDS_INDEX || !inBounds(from)) return OUT_OF_BOUNDS_INDEX;
	const int link = Cave::Entity::Portal::unpackLink(caveEntities[from].targetIndex);
	if (link == 0) return findNearestPortal(from, direction);

	const int fx = from % width;
	const int fy = from / width;
	int best = OUT_OF_BOUNDS_INDEX;
	int bestDist = 0;
	for (int i = 0; i < width * height; ++i) {
		if (i == from) continue;
		if (getEntityType(i) != Cave::Entity::Type::Portal) continue;
		if (Cave::Entity::Portal::unpackId(caveEntities[i].targetIndex) != link) continue;
		const int landing = getIndex(i, direction);
		if (landing == OUT_OF_BOUNDS_INDEX || getEntityTransitioning(landing)) continue;
		if (!hasTrait(Cave::Entity::Trait::Empty, landing)) continue;
		const int dx = (i % width) - fx;
		const int dy = (i / width) - fy;
		const int dist = dx * dx + dy * dy;
		if (best == OUT_OF_BOUNDS_INDEX || dist < bestDist) {
			best = i;
			bestDist = dist;
		}
	}
	return best;
}

bool Cave::Map::handleJimPortal(const int& index, const int& inFront, const Cave::Entity::Direction& direction) {
	if (getEntityType(inFront) != Cave::Entity::Type::Portal) return false;

	const int destPortal = findLinkedPortal(inFront, direction);
	if (destPortal == OUT_OF_BOUNDS_INDEX) return false;

	const int landing = getIndex(destPortal, direction);
	if (landing == OUT_OF_BOUNDS_INDEX) return false;

	caveEntities[index].terminateCurrentTransition();
	setJimMoveAmination(index);
	Cave::Entity::Animation landingAnim = caveEntities[landing].getAnimation();
	caveEntities[landing] = std::move(caveEntities[index]);
	caveEntities[index] = Cave::Entity::Space();
	caveEntities[landing].applyIntoTransition(direction, landingAnim);
	setEntityDirection(landing, direction);
	noteJimMoved(landing);
	m_jimMovedThisTick = true;
	m_snapCameraToJim = true;
	m_game->soundManager.play(Sound::Effect::Haze);
	return true;
}

bool Cave::Map::handleJimComplete(const int& index, const int& inFront) {
	switch (getEntityType(inFront)) {
	case Cave::Entity::Type::ExitDoorOpening:
	case Cave::Entity::Type::ExitDoorOpen: {
		const int pid = caveEntities[index].spawnCredit;
		if (getEntityType(index) == Cave::Entity::Type::KingShipActive)
			setEntity(index, Cave::Entity::KingShipInactive());
		else if (getEntityType(index) == Cave::Entity::Type::JimlinShipActive)
			setEntity(index, Cave::Entity::JimlinShipInactive());
		else
			setEntity(index, Cave::Entity::Space());
		m_game->soundManager.play(Sound::Effect::Yippee);
		if (m_game->isMultiplayer() && m_game->mpPlayerCount() > 1) {
			setEntity(inFront, Cave::Entity::ExitDoorFinished());
			if (pid >= 0 && pid < Net::MaxPlayers) {
				m_playerExited[static_cast<size_t>(pid)] = true;
				m_playerJimIndex[static_cast<size_t>(pid)] = inFront;
			}
			if (!m_game->isMultiplayer() || pid == m_game->mpLocalId())
				m_jimIndex = inFront;
			bool allOut = true;
			for (int i = 0; i < m_game->mpPlayerCount(); ++i) {
				if (!m_playerExited[static_cast<size_t>(i)]) allOut = false;
			}
			if (allOut) {
				// Passing disarms emerald — End→Load must advance, not checkpoint-respawn.
				clearEmeraldCheckpoint();
				m_game->sendSignal(GameSignal::CavePass);
				m_state = Cave::State::Pass;
			}
			return true;
		}
		m_jimIndex = inFront;
		setEntity(inFront, Cave::Entity::ExitDoorComplete());
		// Passing disarms emerald — End→Load must advance, not checkpoint-respawn.
		clearEmeraldCheckpoint();
		m_game->sendSignal(GameSignal::CavePass);
		m_state = Cave::State::Pass;
		return true;
	}
	default:
		return false;
	}
}


void Cave::Map::setJimMoveAmination(const int& index) {
	if (Cave::Entity::isActiveJimlinShip(getEntityType(index))) return;
	(getEntityFacing(index) == Cave::Entity::Facing::LEFT) ?
		setEntityAnimation(index, Cave::Entity::Jim::moveLeftAnimation()) :
		setEntityAnimation(index, Cave::Entity::Jim::moveRightAnimation());
}

void Cave::Map::setJimPushAmination(const int& index) {
	if (Cave::Entity::isActiveJimlinShip(getEntityType(index))) return;
	(getEntityFacing(index) == Cave::Entity::Facing::LEFT) ?
		setEntityAnimation(index, Cave::Entity::Jim::pushLeftAnimation()) :
		setEntityAnimation(index, Cave::Entity::Jim::pushRightAnimation());
}

bool Cave::Map::handleJimEnterShip(const int& index, const int& inFront, const bool& collectMode) {
	if (!collectMode) return false;
	if (!Cave::Entity::isParkedJimlinShip(getEntityType(inFront))) return false;
	if (getEntityTransitioning(index) || getEntityTransitioning(inFront)) return false;

	const int pid = caveEntities[index].spawnCredit;
	const bool kingShip = getEntityType(inFront) == Cave::Entity::Type::KingShipInactive;
	setEntity(index, Cave::Entity::Space());
	if (kingShip)
		setEntity(inFront, Cave::Entity::KingShipActive());
	else
		setEntity(inFront, Cave::Entity::JimlinShipActive());
	caveEntities[inFront].spawnCredit = pid;
	setEntityUpdated(inFront, true);
	noteJimMoved(inFront);
	m_jimMovedThisTick = true;
	m_game->soundManager.play(Sound::Effect::Tube);
	return true;
}

bool Cave::Map::handleJimExitShip(const int& index, const Cave::Entity::Direction& direction) {
	const int dest = getIndex(index, direction);
	if (dest == OUT_OF_BOUNDS_INDEX) return true;
	if (getEntityTransitioning(index) || getEntityTransitioning(dest)) return true;
	const bool empty = hasTrait(Cave::Entity::Trait::Empty, dest);
	const bool dirt = Cave::Entity::isDirtLike(getEntityType(dest));
	if (!empty && !dirt) return true;

	const int pid = caveEntities[index].spawnCredit;
	if (getEntityType(index) == Cave::Entity::Type::KingShipActive)
		setEntity(index, Cave::Entity::KingShipInactive());
	else
		setEntity(index, Cave::Entity::JimlinShipInactive());
	setEntity(dest, Cave::Entity::Jim());
	caveEntities[dest].spawnCredit = pid;
	setEntityUpdated(dest, true);
	noteJimMoved(dest);
	m_jimMovedThisTick = true;
	m_game->soundManager.play(Sound::Effect::Tube);
	return true;
}

void Cave::Map::updateJimlinShip(const int& index) {
	auto& ship = caveEntities[index];
	ship.updateAnimation();
	const int last = (getEntityType(index) == Cave::Entity::Type::KingShipActive)
		? Cave::Entity::KingShipActive::FRAME_COUNT - 1
		: Cave::Entity::JimlinShipActive::FRAME_COUNT - 1;
	const Cave::Entity::Animation anim = ship.getAnimation();
	if (!anim.reverse && anim.currentFrame >= last)
		ship.setAnimationReverse(true);
	else if (anim.reverse && anim.currentFrame <= 0)
		ship.setAnimationReverse(false);

	if (isJimlinPilotShip(index)) {
		updateJimlin(index);
		return;
	}

	noteJimMoved(index);

	const int pid = ship.spawnCredit;
	const Net::PlayerInput in = m_game->mpInput(pid);
	if (in.selfDestruct || m_game->getTime() <= 0) {
		killPlayerAt(index);
		return;
	}
	if (m_game->isFreeCamera()) return;

	Cave::Entity::Direction moveDir = Cave::Entity::Direction::NO_DIRECTION;
	if (in.up)
		moveDir = Cave::Entity::Direction::UP;
	else if (in.down)
		moveDir = Cave::Entity::Direction::DOWN;
	else if (in.right)
		moveDir = Cave::Entity::Direction::RIGHT;
	else if (in.left)
		moveDir = Cave::Entity::Direction::LEFT;

	bool comboActive = false;
	if (in.collect && moveDir != Cave::Entity::Direction::NO_DIRECTION) {
		const int inFront = getIndex(index, moveDir);
		comboActive = inFront != OUT_OF_BOUNDS_INDEX
			&& getEntityType(inFront) == Cave::Entity::Type::Gate;
	}
	if (!comboActive) {
		if (pid >= 0 && pid < Net::MaxPlayers) m_playerGateCombo[static_cast<size_t>(pid)] = false;
		m_jimGateComboHeld = false;
	}

	if (moveDir == Cave::Entity::Direction::NO_DIRECTION) return;

	if (in.collect) {
		const int inFront = getIndex(index, moveDir);
		if (handleJimUseGate(index, inFront, true)) return;
		handleJimExitShip(index, moveDir);
		return;
	}

	Cave::Entity::Facing facing = Cave::Entity::Facing::NEUTRAL;
	Cave::Entity::Trait warpTrait = Cave::Entity::Trait::Empty;
	if (moveDir == Cave::Entity::Direction::RIGHT) {
		facing = Cave::Entity::Facing::RIGHT;
		warpTrait = Cave::Entity::Trait::WarpableRight;
	}
	else if (moveDir == Cave::Entity::Direction::LEFT) {
		facing = Cave::Entity::Facing::LEFT;
		warpTrait = Cave::Entity::Trait::WarpableLeft;
	}
	else if (moveDir == Cave::Entity::Direction::UP) {
		warpTrait = Cave::Entity::Trait::WarpableUp;
	}
	else {
		warpTrait = Cave::Entity::Trait::WarpableDown;
	}
	updateJimMovement(index, facing, moveDir, warpTrait);
}

bool Cave::Map::anyStartDoorPending() const {
	for (int i = 0; i < width * height; ++i) {
		const Cave::Entity::Type type = getEntityType(i);
		if (type == Cave::Entity::Type::StartDoor || type == Cave::Entity::Type::StartDoorOpen)
			return true;
	}
	return false;
}

void Cave::Map::updateStartDoor(const int& index) {
	if (!m_introDelayOccurred) return;
	const int assigned = caveEntities[index].spawnCredit;
	setEntity(index, Cave::Entity::StartDoorOpen());
	caveEntities[index].spawnCredit = assigned;
	m_game->soundManager.play(Sound::Effect::Open);
}

void Cave::Map::updateStartDoorOpen(const int& index) {
	updateEntityAnimation(index);

	if (caveEntities[index].animationLoopCompleted()) {
		const int assigned = caveEntities[index].spawnCredit;
		if (assigned > 0) {
			setEntity(index, Cave::Entity::Jim());
			caveEntities[index].spawnCredit = assigned - 1;
			noteJimMoved(index);
		}
		else {
			setEntity(index, Cave::Entity::Space());
		}
		if (m_state == Cave::State::Intro && !anyStartDoorPending()
			&& !m_game->isQuitConfirmOpen() && !m_game->onMainMenu()) {
			enterCavePlay();
		}
	}
}

void Cave::Map::updateExitDoor(const int& index) {
	if (m_game->caveQuotaReached()) {
		setEntity(index, Cave::Entity::ExitDoorOpening());
	}
}