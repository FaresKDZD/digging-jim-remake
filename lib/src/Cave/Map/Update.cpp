#include "Cave/Map/Map.h"
#include "Cave/Entity/Jim.h"
#include "Cave/Entity/Water.h"
#include "Image/Texture.h"
#include "Utils/Random.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>

std::vector<int> Cave::Map::preUpdateCaveEntities() {
	if (!editorIdle())
		hoistWandererCosmics();
	ensureCosmicUnder();
	ensureSoulBulletUnder();
	for (int index = 0; index < width * height; ++index) {
		if (index < static_cast<int>(m_cosmicOver.size()))
			m_cosmicOver[static_cast<size_t>(index)].updateTransition();
		if (index < static_cast<int>(m_soulBulletUnder.size()))
			m_soulBulletUnder[static_cast<size_t>(index)].updateTransition();
	}
	if (m_TickCounter.onTick()) {
		updateTrapOpenOverlays();
		updateCoralBudOverlays();
		updateMimicTurnOverlays();
		updateMimicMorphTimers();
		updateHiveHunterBubbleOverlays();
	}
	// Mount/detach handoff every frame so the overlay swap has no empty gap.
	updateParasiteOverlays();

	std::vector<int> indicies;
	for (int index = 0; index < width * height; ++index) {
		updateEntityTransition(index);
		if (index < static_cast<int>(m_questoCover.size())
			&& m_questoCover[static_cast<size_t>(index)].getType() == Cave::Entity::Type::Questo
			&& !getEntityTransitioning(index)) {
			Cave::Entity::Base saved = std::move(m_questoCover[static_cast<size_t>(index)]);
			m_questoCover[static_cast<size_t>(index)] = Cave::Entity::Base();
			if (saved.dutyTicks < 0)
				saved.dutyTicks = Cave::Entity::Questo::count(saved);
			if (saved.dutyTicks > 0)
				saved.dutyTicks--;
			// Slide just finished — let this frame's suction step pick up the next tile.
			saved.spawnCredit = 1;
			saved.clearTransition();
			caveEntities[static_cast<size_t>(index)] = std::move(saved);
		}
		if (hasTrait(Cave::Entity::Trait::Immutable, index)) continue;
		if (hasTrait(Cave::Entity::Trait::Static, index)) continue;
		if (!m_TickCounter.onTick()) continue;
		// Hold released trap / Mimic-turn monsters still until the overlay finishes.
		// Bubbled hive prey stay in the update list (animation + fall/push) but skip AI.
		if (index < static_cast<int>(m_cosmicOver.size())) {
			const Cave::Entity::Type overType = m_cosmicOver[static_cast<size_t>(index)].getType();
			if (overType == Cave::Entity::Type::TrapOpen
				|| overType == Cave::Entity::Type::MimicTurn)
				continue;
		}
		// Hold while mounting + while the infest overlay strip plays; then walk again.
		if (Cave::Entity::Viro::isHoldingHost(caveEntities[static_cast<size_t>(index)])) {
			setEntityMoving(index, false);
			if (m_TickCounter.onTick())
				updateEntityAnimation(index);
			continue;
		}
		// Freeze when a chasing Viro is 1–2 tiles away (see viroShouldFreezePrey).
		if (viroShouldFreezePrey(index)) {
			setEntityMoving(index, false);
			if (!getEntityTransitioning(index))
				updateEntityAnimation(index);
			continue;
		}
		// Compressor prey: stay put after TrapOpen clears until the suck starts.
		{
			const int below = getIndex(index, Cave::Entity::Direction::DOWN);
			if (inBounds(below)
				&& getEntityType(below) == Cave::Entity::Type::Compressor) {
				using C = Cave::Entity::Compressor;
				const int mode = C::mode(caveEntities[below]);
				if ((mode == C::MODE_OPENING || mode == C::MODE_SUCKING)
					&& caveEntities[below].targetIndex == index)
					continue;
			}
		}
		indicies.emplace_back(index);
		setEntityUpdated(index, false);
	}

	m_traversingDirt = false;
	m_grouperAlarmed = false;
	m_jimMovedThisTick = false;
	m_jimIndexAtTickStart = m_jimIndex;
	m_playerJimIndexAtTickStart = m_playerJimIndex;
	if (m_TickCounter.onTick()) {
		m_supportDugOrExploded.assign(static_cast<size_t>(width * height), 0);
		m_fallableVacated.assign(static_cast<size_t>(width * height), 0);
		m_jimlinAtTickStart.assign(static_cast<size_t>(width * height), 0);
		m_planktonCount = 0;
		for (int i = 0; i < width * height; ++i) {
			if (Cave::Entity::isJimlin(getEntityType(i)))
				m_jimlinAtTickStart[static_cast<size_t>(i)] = 1;
			if (getEntityType(i) == Cave::Entity::Type::Plankton)
				m_planktonCount++;
		}
		rebuildHiveRooms();
		refreshHiveGameplayCaches();
		m_hiveCensusValid = false;
	}

	if (m_amoebaChecked && m_amobeaIsTrapped) m_amoebaIsCompletelyTrapped = true;
	if (m_amoebaGrowthCount >= m_amoebaGrowthMax) m_amoebaSurpassedMaxGrowth = true;
	m_amobeaIsTrapped = true;
	m_amoebaChecked = false;
	return indicies;
}

void Cave::Map::updateCaveEntities(const std::vector<int> indicies) {
	refreshJimlinBlockCache();
	if (Utils::TickCounter::onTick() && !editorIdle() && m_state == Cave::State::Play)
		tickCoveredPrivateGates();
	m_cameraSpeed = 4;
	switch (m_state) {
	case Cave::State::Intro:
		updateEntityDuringIntro(indicies);
		break;
	case Cave::State::Play:
		[[fallthrough]];
	case Cave::State::Pass:
		[[fallthrough]];
	case Cave::State::Fail:
		updateActiveEntity(indicies);
		break;
	case Cave::State::Load:
		[[fallthrough]];
	case Cave::State::Pause:
		[[fallthrough]];
	case Cave::State::End:
		updateInactiveEntity(indicies);
		break;
	default:
		break;
	}

	if (editorIdle()) {
		if (m_game->soundManager.isPlaying(Sound::Effect::Dig))
			m_game->soundManager.stop(Sound::Effect::Dig);
		if (m_game->soundManager.isPlaying(Sound::Effect::MagicWall))
			m_game->soundManager.stop(Sound::Effect::MagicWall);
		if (m_game->soundManager.isPlaying(Sound::Effect::Amoeba))
			m_game->soundManager.stop(Sound::Effect::Amoeba);
		if (m_game->soundManager.isPlaying(Sound::Effect::Wawa))
			m_game->soundManager.stop(Sound::Effect::Wawa);
		m_game->soundManager.fadeOut(Sound::Effect::Agent);
		m_game->soundManager.fadeOut(Sound::Effect::Puppeteer);
		m_game->soundManager.fadeOut(Sound::Effect::Quasar);
		m_game->soundManager.fadeOut(Sound::Effect::Sentinel);
		return;
	}

	// Handle audio when Jim is traversing through dirt.
	// The sound plays on loop so long as Jim continues to traverse through dirt.
	if (m_traversingDirt && !m_game->soundManager.isPlaying(Sound::Effect::Dig)) {
		m_game->soundManager.loop(Sound::Effect::Dig);
	}
	else if (!m_traversingDirt && m_game->soundManager.isPlaying(Sound::Effect::Dig)) {
		m_game->soundManager.stop(Sound::Effect::Dig);
	}

	// Grouper alarm ambience loops while any Grouper is alarmed.
	if (m_grouperAlarmed && !m_game->soundManager.isPlaying(Sound::Effect::Wawa)) {
		m_game->soundManager.loop(Sound::Effect::Wawa);
	}
	else if (!m_grouperAlarmed && m_game->soundManager.isPlaying(Sound::Effect::Wawa)) {
		m_game->soundManager.stop(Sound::Effect::Wawa);
	}

	// Magic wall timer counts down while started, but freezes during pause.
	if (m_state != Cave::State::Pause) {
		if (m_magicWallTimer > 0 && m_magicWallStarted)
			m_magicWallTimer--;
		else if (m_magicWallStarted && m_magicWallTimer <= 0) {
			for (int i = 0; i < width * height; ++i) {
				if (getEntityType(i) == Cave::Entity::Type::MagicWallActive)
					setEntity(i, Cave::Entity::MagicWallUsed());
			}
		}
	}

	bool hasActiveMagicWall = false;
	for (int i = 0; i < width * height; ++i) {
		if (getEntityType(i) == Cave::Entity::Type::MagicWallActive) {
			hasActiveMagicWall = true;
			break;
		}
	}
	if (hasActiveMagicWall) {
		if (!m_game->soundManager.isPlaying(Sound::Effect::MagicWall))
			m_game->soundManager.loop(Sound::Effect::MagicWall);
	}
	else if (m_game->soundManager.isPlaying(Sound::Effect::MagicWall)) {
		m_game->soundManager.stop(Sound::Effect::MagicWall);
	}

	// Handle all amoeba logic
	// Amoeba sound will play on loop so long as it is present in the cave.
	if (m_state == Cave::State::Play) {
		if (m_amoebaChecked && !m_game->soundManager.isPlaying(Sound::Effect::Amoeba)) {
			m_game->soundManager.loop(Sound::Effect::Amoeba);
		}
		else if (!m_amoebaChecked && m_game->soundManager.isPlaying(Sound::Effect::Amoeba)) {
			m_game->soundManager.stop(Sound::Effect::Amoeba);
		}
	}
	else if (
		m_state != Cave::State::Pause &&
		m_state != Cave::State::Fail &&
		m_state != Cave::State::Pass &&
		m_game->soundManager.isPlaying(Sound::Effect::Amoeba)
		) {
		m_game->soundManager.stop(Sound::Effect::Amoeba);
	}

	// Ability SFX: let natural ability end keep the clip's baked fade-out.
	// Soft-cut when the emitter dies (and none remain), or on pass / load / end —
	// but NOT on Fail (keep playing through the death screen until Enter restarts).
	{
		using A = Cave::Entity::Agent;
		using Q = Cave::Entity::Quasar;
		using S = Cave::Entity::Sentinel;
		using P = Cave::Entity::Puppeteer;
		std::vector<int> currentAggro;
		std::vector<int> currentQuasarBeam;
		std::vector<int> currentSentinelPulse;
		std::vector<int> currentPuppeteerPossess;
		currentAggro.reserve(m_agentAggroIndices.size());
		currentQuasarBeam.reserve(m_quasarBeamSoundIndices.size());
		currentSentinelPulse.reserve(m_sentinelPulseSoundIndices.size());
		currentPuppeteerPossess.reserve(m_puppeteerPossessSoundIndices.size());
		if (m_state == Cave::State::Play
			|| m_state == Cave::State::Pause
			|| m_state == Cave::State::Fail) {
			for (int i = 0; i < width * height; ++i) {
				const Cave::Entity::Base& ent = caveEntities[static_cast<size_t>(i)];
				if (A::isAggroPhase(ent))
					currentAggro.push_back(i);
				if (Q::isBeamActive(ent))
					currentQuasarBeam.push_back(i);
				if (S::isPulsing(ent))
					currentSentinelPulse.push_back(i);
				if (P::isPossessWaving(ent))
					currentPuppeteerPossess.push_back(i);
			}
		}

		auto anyDied = [this](const std::vector<int>& prev, Cave::Entity::Type type) {
			for (int p : prev) {
				if (!inBounds(p) || getEntityType(p) != type)
					return true;
			}
			return false;
		};

		const bool forcedCut = m_state != Cave::State::Play
			&& m_state != Cave::State::Pause
			&& m_state != Cave::State::Fail;
		if (forcedCut || (anyDied(m_agentAggroIndices, Cave::Entity::Type::Agent) && currentAggro.empty()))
			m_game->soundManager.fadeOut(Sound::Effect::Agent);
		if (forcedCut || (anyDied(m_quasarBeamSoundIndices, Cave::Entity::Type::Quasar) && currentQuasarBeam.empty()))
			m_game->soundManager.fadeOut(Sound::Effect::Quasar);
		if (forcedCut || (anyDied(m_sentinelPulseSoundIndices, Cave::Entity::Type::Sentinel) && currentSentinelPulse.empty()))
			m_game->soundManager.fadeOut(Sound::Effect::Sentinel);
		if (forcedCut || (anyDied(m_puppeteerPossessSoundIndices, Cave::Entity::Type::Puppeteer) && currentPuppeteerPossess.empty()))
			m_game->soundManager.fadeOut(Sound::Effect::Puppeteer);

		m_agentAggroIndices = std::move(currentAggro);
		m_quasarBeamSoundIndices = std::move(currentQuasarBeam);
		m_sentinelPulseSoundIndices = std::move(currentSentinelPulse);
		m_puppeteerPossessSoundIndices = std::move(currentPuppeteerPossess);
	}

	if (!editorIdle() && (m_state == Cave::State::Play || m_state == Cave::State::Pass)) {
		if (m_chaosFreezeTicks > 0) {
			--m_chaosFreezeTicks;
			if (m_chaosFreezeTicks == 0)
				chaosPetrifyMonsters();
		}
	}
}

void Cave::Map::updateFallableEntities(const std::vector<int>& indicies) {
	for (int index : indicies) {
		if (getEntityUpdated(index)) continue;
		if (!isFallableEntity(index)) continue;
		setEntityUpdated(index, true);
		Cave::Entity::Type type = getEntityType(index);
		if (Cave::Entity::Viro::isHoldingHost(caveEntities[static_cast<size_t>(index)])) {
			setEntityMoving(index, false);
			updateEntityAnimation(index);
			continue;
		}
		if (m_chaosFreezeTicks > 0 && isChaosFreezeTarget(type)) {
			updateEntityAnimation(index);
			continue;
		}
		if (isMonsterImpactFrozen(index)) {
			updateEntityAnimation(index);
			continue;
		}
		// Bubbled prey: fall like a boulder, keep anim, no AI.
		// updateFallableEntity already advances animation once — don't double it.
		if (isHiveBubbled(index)) {
			updateFallableEntity(index);
			continue;
		}
		// Fallables (e.g. Patrol) must still use possess hunt AI, not their wander update.
		if (Cave::Entity::Puppeteer::isUnderPossess(caveEntities[static_cast<size_t>(index)])) {
			updatePuppeteerPossessed(index);
			continue;
		}
		auto it = m_entityUpdateMap.find(type);
		if (it != m_entityUpdateMap.end())
			it->second(index);
		else
			updateFallableEntity(index);
	}
}

void Cave::Map::updateExpandingWalls(const std::vector<int>& indicies) {
	for (int index : indicies) {
		if (getEntityUpdated(index)) continue;
		const Cave::Entity::Type type = getEntityType(index);
		if (type != Cave::Entity::Type::HorizontalWall && type != Cave::Entity::Type::VerticalWall)
			continue;
		setEntityUpdated(index, true);
		if (type == Cave::Entity::Type::HorizontalWall)
			updateHorizontalWall(index);
		else
			updateVerticalWall(index);
	}
}

void Cave::Map::updateActiveEntity(const std::vector<int> indicies) {
	if (m_cosmicGenesis) {
		for (int index : indicies) {
			if (getEntityUpdated(index)) continue;
			const Cave::Entity::Type type = getEntityType(index);
			if (type != Cave::Entity::Type::Singularity && type != Cave::Entity::Type::SingularityExplosion)
				continue;
			setEntityUpdated(index, true);
			auto it = m_entityUpdateMap.find(type);
			if (it != m_entityUpdateMap.end())
				it->second(index);
		}
		updateOverlayCosmics();
		advanceCosmicGenesis();
		return;
	}

	updateSingerBlocks();

	for (int i = 0; i < width * height; ++i) {
		const Cave::Entity::Type type = getEntityType(i);
		if (!Cave::Entity::isPlayer(type)) continue;
		if (m_editorSimulate && type == Cave::Entity::Type::Jim) {
			setEntityUpdated(i, true);
			updateJimIdle(i);
			updateEntityAnimation(i);
			continue;
		}
		if (getEntityUpdated(i)) continue;
		setEntityUpdated(i, true);
		auto playerUpdate = m_entityUpdateMap.find(type);
		if (playerUpdate != m_entityUpdateMap.end())
			playerUpdate->second(i);
	}

	updateFallableEntities(indicies);
	updateExpandingWalls(indicies);

	for (int index : indicies) {
		if (getEntityUpdated(index)) continue;

		setEntityUpdated(index, true);
		Cave::Entity::Type type = getEntityType(index);
		// Re-check after earlier entities (e.g. Viro above/left) may have just mounted
		// or stepped to one tile away.
		if (Cave::Entity::Viro::isHoldingHost(caveEntities[static_cast<size_t>(index)])) {
			setEntityMoving(index, false);
			updateEntityAnimation(index);
			continue;
		}
		if (viroShouldFreezePrey(index)) {
			setEntityMoving(index, false);
			updateEntityAnimation(index);
			continue;
		}
		if (m_chaosFreezeTicks > 0 && isChaosFreezeTarget(type)) {
			updateEntityAnimation(index);
			continue;
		}
		if (isMonsterImpactFrozen(index)) {
			// Puffer stays locked on its deflated pose for the whole freeze.
			if (type == Cave::Entity::Type::Puffer)
				freezePufferIdle(index);
			else
				updateEntityAnimation(index);
			continue;
		}
		if (isHiveBubbled(index)) {
			updateEntityAnimation(index);
			continue;
		}
		if (Cave::Entity::Puppeteer::isUnderPossess(caveEntities[static_cast<size_t>(index)])) {
			updatePuppeteerPossessed(index);
			continue;
		}
		auto it = m_entityUpdateMap.find(type);
		if (it != m_entityUpdateMap.end()) {
			it->second(index);
		}
	}
	if (m_TickCounter.onTick())
		updateCoveredFlipflops();
	updateOverlayCosmics();
	updateBuriedSoulBullets();
	// After Jim / fallables / monsters have all stepped — full 11x11 coverage.
	updateAgentWaveKills();
	updateQuasarBeamKills();
	updateSentinelPulses();
	updateSentinelBubbles();
	if (!m_quotaReached && m_game->caveQuotaReached()) {
		// If Jim was ever in this cave, play the unlock sound when quota is reached
		if (m_jimIndex != OUT_OF_BOUNDS_INDEX) m_game->soundManager.play(Sound::Effect::Unlock);
		m_quotaReached = true;
	}
}

namespace {

void tickFlipflop(Cave::Entity::Base& e, bool occupied, bool& explode, bool& flipped) {
	using F = Cave::Entity::Flipflop;
	explode = false;
	flipped = false;
	const int count = F::FRAME_COUNT;
	int frame = e.getAnimation().currentFrame;
	if (frame < 0) frame = 0;
	if (frame >= count) frame = count - 1;

	switch (F::phase(e)) {
	case F::PHASE_SOLID:
		if (--e.spawnCredit > 0) {
			e.setAnimationFrame(0);
			break;
		}
		e.extra = F::PHASE_OPENING;
		e.setAnimationFrame(0);
		flipped = true;
		break;
	case F::PHASE_OPENING:
		if (frame + 1 >= count - 1) {
			// Last frame of the opening sheet is already the passable pose.
			e.extra = F::PHASE_PASSABLE;
			F::applyPassable(e);
			e.spawnCredit = F::HOLD_TICKS;
			e.setAnimationFrame(count - 1);
		}
		else {
			e.setAnimationFrame(frame + 1);
		}
		break;
	case F::PHASE_PASSABLE:
		if (--e.spawnCredit > 0) {
			e.setAnimationFrame(count - 1);
			break;
		}
		e.extra = F::PHASE_CLOSING;
		F::applyPassable(e);
		e.setAnimationFrame(count - 1);
		flipped = true;
		break;
	case F::PHASE_CLOSING: {
		const int next = frame - 1;
		// Frames 1 and 0 are the last two of the reverse and already block.
		if (next <= 1) {
			if (occupied) {
				explode = true;
				break;
			}
			if (next <= 0) {
				F::applySolid(e);
				e.spawnCredit = F::HOLD_TICKS;
			}
			else {
				F::seal(e);
				e.setAnimationFrame(next);
			}
		}
		else {
			e.setAnimationFrame(next);
		}
		break;
	}
	default:
		F::applySolid(e);
		e.spawnCredit = F::HOLD_TICKS;
		break;
	}
}

} // namespace

void Cave::Map::noteQuestoKill(Cave::Entity::Type type) {
	using Q = Cave::Entity::Questo;
	if (width <= 0) return;
	for (int index = 0; index < width * height; ++index) {
		if (getEntityType(index) != Cave::Entity::Type::Questo) continue;
		Cave::Entity::Base& e = caveEntities[static_cast<size_t>(index)];
		if (Q::kind(e) != Q::KIND_KILL || Q::monster(e) != type) continue;
		if (e.dutyTicks < 0) e.dutyTicks = Q::count(e);
		if (e.dutyTicks <= 0) continue;
		e.dutyTicks--;
		if (e.dutyTicks == 0) {
			const int qx = index % width;
			const int qy = index / width;
			auto close = [&](int jim) {
				if (!inBounds(jim)) return false;
				return std::abs((jim % width) - qx) <= 4 && std::abs((jim / width) - qy) <= 4;
			};
			bool near = close(m_jimIndex);
			if (!near) {
				for (int jim : m_playerJimIndex)
					if (close(jim)) { near = true; break; }
			}
			Q::setMode(e, Q::mode(e), near);
		}
	}
}

void Cave::Map::updateQuestos() {
	using Q = Cave::Entity::Questo;
	m_questoBubbles.clear();
	if (width <= 0 || height <= 0) return;

	auto playerNear = [&](int index) {
		const int qx = index % width;
		const int qy = index / width;
		auto close = [&](int jim) {
			if (!inBounds(jim)) return false;
			const int dx = std::abs((jim % width) - qx);
			const int dy = std::abs((jim / width) - qy);
			return dx <= 4 && dy <= 4;
		};
		if (close(m_jimIndex)) return true;
		for (int jim : m_playerJimIndex)
			if (close(jim)) return true;
		return false;
	};

	static constexpr int kBlink[] = { 0, 1, 2, 1, 0 };
	static constexpr int kBlinkCount = 5;

	for (int index = 0; index < width * height; ++index) {
		const bool covered = index < static_cast<int>(m_questoCover.size())
			&& m_questoCover[static_cast<size_t>(index)].getType() == Cave::Entity::Type::Questo;
		if (getEntityType(index) != Cave::Entity::Type::Questo && !covered) continue;
		auto pushBubble = [&](float scale) {
			if (scale <= 0.f) return;
			QuestoBubble bubble;
			bubble.x = static_cast<float>((index % width) * 32 + 16);
			bubble.y = static_cast<float>((index / width) * 32 + 16);
			bubble.scale = scale;
			bubble.index = index;
			m_questoBubbles.push_back(bubble);
		};
		if (covered && getEntityType(index) != Cave::Entity::Type::Questo) {
			if (playerNear(index)) pushBubble(1.f);
			continue;
		}
		Cave::Entity::Base& e = caveEntities[static_cast<size_t>(index)];
		const bool near = playerNear(index);
		const int mode = Q::mode(e);

		if (e.dutyTicks < 0)
			e.dutyTicks = Q::count(e);
		auto findDelivery = [&]() -> int {
			const int kind = Q::kind(e);
			if (Q::remaining(e) <= 0) return -1;
			if (kind != Q::KIND_CAPTURE && kind != Q::KIND_PETS) return -1;
			const Cave::Entity::Type want = Q::monster(e);
			const int qx = index % width;
			const int qy = index / width;
			int best = -1;
			int bestD = 99;
			for (int dy = -4; dy <= 4; ++dy) {
				for (int dx = -4; dx <= 4; ++dx) {
					const int x = qx + dx;
					const int y = qy + dy;
					if (x < 0 || y < 0 || x >= width || y >= height) continue;
					const int cell = y * width + x;
					if (cell == index) continue;
					const Cave::Entity::Type type = getEntityType(cell);
					bool match = false;
					if (kind == Q::KIND_PETS)
						match = type == Cave::Entity::Type::Pet;
					else if (type == Cave::Entity::Type::TrapFull)
						match = static_cast<Cave::Entity::Type>(caveEntities[cell].spawnCredit) == want;
					if (!match) continue;
					const int dist = std::max(std::abs(dx), std::abs(dy));
					if (dist < bestD) { bestD = dist; best = cell; }
				}
			}
			return best;
		};
		auto stepToward = [&](int from) {
			if (getEntityTransitioning(from)) return false;
			const int fx = from % width;
			const int fy = from / width;
			const int qx = index % width;
			const int qy = index / width;
			const int sx = (qx > fx) - (qx < fx);
			const int sy = (qy > fy) - (qy < fy);
			auto attempt = [&](int mx, int my) {
				if (mx == 0 && my == 0) return false;
				const int nx = fx + mx;
				const int ny = fy + my;
				if (nx < 0 || ny < 0 || nx >= width || ny >= height) return false;
				const int next = ny * width + nx;
				using D = Cave::Entity::Direction;
				const D dir = mx > 0 ? D::RIGHT : mx < 0 ? D::LEFT : my > 0 ? D::DOWN : D::UP;
				if (next == index) {
					if (static_cast<int>(m_questoCover.size()) != width * height)
						m_questoCover.assign(static_cast<size_t>(width * height), Cave::Entity::Base());
					if (m_questoCover[static_cast<size_t>(index)].getType() == Cave::Entity::Type::Questo)
						return false;
					Cave::Entity::Base saved = caveEntities[static_cast<size_t>(index)];
					if (!moveEntity(from, dir)) return false;
					saved.clearTransition();
					m_questoCover[static_cast<size_t>(index)] = std::move(saved);
					return true;
				}
				if (getEntityType(next) != Cave::Entity::Type::Space
					&& !hasTrait(Cave::Entity::Trait::Empty, next))
					return false;
				return moveEntity(from, dir);
			};
			if (std::abs(qx - fx) >= std::abs(qy - fy))
				return attempt(sx, 0) || attempt(0, sy);
			return attempt(0, sy) || attempt(sx, 0);
		};

		const bool finishing = mode == Q::MODE_DONE_OPEN || mode == Q::MODE_DONE_HOLD
			|| mode == Q::MODE_DONE_REST;
		const bool sucking = mode == Q::MODE_SUCK_OPEN || mode == Q::MODE_SUCK
			|| mode == Q::MODE_SUCK_CLOSE;

		if (!near && !finishing && !sucking)
			Q::setMode(e, mode, false);

		if (!finishing && !sucking && findDelivery() >= 0
			&& (mode == Q::MODE_IDLE || mode == Q::MODE_BLINK || mode == Q::MODE_TALK)) {
			Q::setMode(e, Q::MODE_SUCK_OPEN, Q::latched(e));
			e.targetIndex = 0;
			e.spawnCredit = Q::STEP_FRAMES;
			Q::showAaa(e, 0);
		}
		else if (!finishing && !sucking && Q::kind(e) != Q::KIND_NONE
			&& Q::remaining(e) <= 0 && near && !Q::latched(e)
			&& (mode == Q::MODE_IDLE || mode == Q::MODE_BLINK)) {
			Q::setMode(e, Q::MODE_DONE_OPEN, true);
			e.targetIndex = 0;
			e.spawnCredit = Q::STEP_FRAMES;
			Q::showAaa(e, 0);
		}
		else if (near && !Q::latched(e) && !finishing && !sucking && mode != Q::MODE_TALK) {
			Q::setMode(e, Q::MODE_TALK, true);
			e.spawnCredit = 0;
			e.targetIndex = 0;
			Q::showAaa(e, 0);
			m_game->soundManager.play(Sound::Effect::QuestoSpeech);
		}

		if (Q::mode(e) == Q::MODE_SUCK_OPEN || Q::mode(e) == Q::MODE_SUCK
			|| Q::mode(e) == Q::MODE_SUCK_CLOSE || Q::mode(e) == Q::MODE_DONE_OPEN
			|| Q::mode(e) == Q::MODE_DONE_HOLD || Q::mode(e) == Q::MODE_DONE_REST) {
			const int cur = Q::mode(e);
			if (cur == Q::MODE_SUCK_OPEN) {
				Q::showAaa(e, std::clamp(e.targetIndex, 0, 3));
				if (near) pushBubble(1.f);
				if (--e.spawnCredit > 0) continue;
				e.spawnCredit = Q::STEP_FRAMES;
				if (e.targetIndex < 3) e.targetIndex++;
				else Q::setMode(e, Q::MODE_SUCK, Q::latched(e));
				Q::showAaa(e, std::min(e.targetIndex, 3));
				continue;
			}
			if (cur == Q::MODE_SUCK) {
				Q::showAaa(e, 3);
				if (near) pushBubble(1.f);
				if (--e.spawnCredit <= 0) {
					e.spawnCredit = Q::STEP_FRAMES;
					const int delivery = findDelivery();
					if (delivery >= 0)
						stepToward(delivery);
					else if (Q::remaining(e) <= 0 && near) {
						Q::setMode(e, Q::MODE_DONE_HOLD, true);
						e.spawnCredit = Q::HOLD_TIME;
						e.targetIndex = 3;
						m_game->soundManager.play(Sound::Effect::QuestoComplete);
					}
					else {
						Q::setMode(e, Q::MODE_SUCK_CLOSE, near);
						e.targetIndex = 3;
						e.spawnCredit = Q::STEP_FRAMES;
					}
				}
				continue;
			}
			if (cur == Q::MODE_SUCK_CLOSE) {
				Q::showAaa(e, std::clamp(e.targetIndex, 0, 3));
				if (--e.spawnCredit > 0) continue;
				e.spawnCredit = Q::STEP_FRAMES;
				if (e.targetIndex > 0) {
					e.targetIndex--;
					Q::showAaa(e, e.targetIndex);
				}
				else {
					Q::setMode(e, Q::MODE_IDLE, near);
					e.spawnCredit = Q::IDLE_WAIT;
					e.targetIndex = 0;
					Q::showIdle(e, 0);
				}
				continue;
			}
			if (cur == Q::MODE_DONE_OPEN) {
				Q::showAaa(e, std::clamp(e.targetIndex, 0, 3));
				if (--e.spawnCredit > 0) continue;
				e.spawnCredit = Q::STEP_FRAMES;
				if (e.targetIndex < 3) {
					e.targetIndex++;
					Q::showAaa(e, e.targetIndex);
				}
				else {
					Q::setMode(e, Q::MODE_DONE_HOLD, true);
					e.spawnCredit = Q::HOLD_TIME;
					e.targetIndex = 3;
					m_game->soundManager.play(Sound::Effect::QuestoComplete);
				}
				continue;
			}
			if (cur == Q::MODE_DONE_HOLD) {
				Q::showAaa(e, 3);
				if (--e.spawnCredit > 0) continue;
				Q::setMode(e, Q::MODE_DONE_REST, true);
				e.targetIndex = 4;
				e.spawnCredit = Q::STEP_FRAMES;
				Q::showAaa(e, 4);
				continue;
			}
			Q::showAaa(e, std::clamp(e.targetIndex, 0, Q::AAA_COUNT - 1));
			if (--e.spawnCredit > 0) continue;
			e.spawnCredit = Q::STEP_FRAMES;
			if (e.targetIndex < Q::AAA_COUNT - 1) {
				e.targetIndex++;
				Q::showAaa(e, e.targetIndex);
			}
			else
				setEntity(index, Cave::Entity::Space());
			continue;
		}

		if (Q::mode(e) == Q::MODE_TALK) {
			const int elapsed = ++e.spawnCredit;
			if (elapsed <= Q::TALK_TIME) {
				if (elapsed > 0 && (elapsed % Q::STEP_FRAMES) == 0) {
					int frame = e.targetIndex;
					if (frame < 0) frame = 0;
					if (frame > Q::TALK_FRAMES - 1) frame = Q::TALK_FRAMES - 1;
					int dir = 1;
					if (frame <= 0) dir = 1;
					else if (frame >= Q::TALK_FRAMES - 1) dir = -1;
					else dir = (Utils::randomInteger(0, 1) == 0) ? -1 : 1;
					frame += dir;
					e.targetIndex = frame;
				}
				Q::showAaa(e, e.targetIndex);
			}
			else {
				Q::showIdle(e, 0);
			}

			float scale = 0.f;
			if (elapsed <= Q::BUBBLE_TIME)
				scale = static_cast<float>(elapsed) / static_cast<float>(Q::BUBBLE_TIME);
			else if (elapsed <= Q::TALK_TIME)
				scale = 1.f;
			else if (elapsed <= Q::TALK_TIME + Q::BUBBLE_TIME) {
				const int out = elapsed - Q::TALK_TIME;
				scale = 1.f - static_cast<float>(out) / static_cast<float>(Q::BUBBLE_TIME);
			}
			else {
				Q::setMode(e, Q::MODE_IDLE, near);
				e.spawnCredit = Q::IDLE_WAIT;
				e.targetIndex = 0;
				Q::showIdle(e, 0);
				continue;
			}

			if (scale > 0.f) pushBubble(scale);
			continue;
		}

		if (Q::mode(e) == Q::MODE_BLINK) {
			if (--e.spawnCredit > 0) {
				const int step = std::clamp(e.targetIndex, 0, kBlinkCount - 1);
				Q::showIdle(e, kBlink[step]);
				continue;
			}
			e.targetIndex++;
			if (e.targetIndex >= kBlinkCount) {
				Q::setMode(e, Q::MODE_IDLE, false);
				e.spawnCredit = Q::IDLE_WAIT;
				e.targetIndex = 0;
				Q::showIdle(e, 0);
				continue;
			}
			e.spawnCredit = Q::STEP_FRAMES;
			Q::showIdle(e, kBlink[e.targetIndex]);
			continue;
		}

		Q::showIdle(e, 0);
		if (--e.spawnCredit > 0) continue;
		e.spawnCredit = Q::IDLE_WAIT;
		if (Utils::randomInteger(0, 1) != 0) continue;
		Q::setMode(e, Q::MODE_BLINK, false);
		e.targetIndex = 0;
		e.spawnCredit = Q::STEP_FRAMES;
		Q::showIdle(e, 0);
	}
}

void Cave::Map::drawQuestoBubbles(sf::RenderTarget& target) const {
	if (m_questoBubbles.empty()) return;
	static sf::Texture bubbleTex;
	static bool tried = false;
	static bool ready = false;
	if (!tried) {
		tried = true;
		ready = bubbleTex.loadFromFile("./assets/custom_assets/questo_speach_bubble.png");
		if (ready) bubbleTex.setSmooth(false);
	}
	if (!ready) return;

	const sf::Vector2u size = bubbleTex.getSize();
	if (size.x == 0 || size.y == 0) return;
	const sf::Vector2f origin(static_cast<float>(size.x) * 0.5f, static_cast<float>(size.y) * 0.5f);

	static int altClock = 0;
	altClock++;
	const bool alt = ((altClock / Cave::Entity::Questo::ALT_TIME) % 2) != 0;

	const sf::Texture* tiles = nullptr;
	int cols = 0;
	try {
		tiles = &m_game->imageManager.getTexture(Image::Texture::CaveTiles);
		cols = static_cast<int>(tiles->getSize().x) / 32;
	}
	catch (...) {
		tiles = nullptr;
	}
	const sf::Texture* font = nullptr;
	try {
		font = &m_game->imageManager.getTexture(Image::Texture::GameFont);
	}
	catch (...) {
		font = nullptr;
	}

	auto drawFrame = [&](int frame, float cx, float cy, float scale) {
		if (!tiles || frame < 0 || cols <= 0 || scale <= 0.f) return;
		const int tx = frame % cols;
		const int ty = frame / cols;
		sf::Sprite icon(*tiles, sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
		icon.setOrigin({ 16.f, 16.f });
		icon.setPosition({ cx, cy });
		icon.setScale({ scale, scale });
		target.draw(icon);
	};
	auto drawX = [&](float cx, float cy, float scale) {
		if (!font || scale <= 0.f) return;
		// GameFont charset: "0123456789ABC...XYZ..." so 'X' is column 33, row 0.
		constexpr int xGlyph = 33;
		const float dw = 12.f * scale;
		const float dh = 20.f * scale;
		sf::Sprite glyph(*font, sf::IntRect(sf::Vector2i(xGlyph * 16, 0), sf::Vector2i(16, 32)));
		glyph.setPosition({ cx - dw * 0.5f, cy - dh * 0.5f });
		glyph.setScale({ dw / 16.f, dh / 32.f });
		target.draw(glyph);
	};
	auto drawNumber = [&](int number, float cx, float cy, float scale) {
		if (!font || number < 0) return;
		if (number > 99) number = 99;
		const int digits = (number >= 10) ? 2 : 1;
		const float dw = 12.f * scale;
		const float dh = 20.f * scale;
		float x = cx - dw * digits * 0.5f;
		int div = (digits == 2) ? 10 : 1;
		for (int i = 0; i < digits; ++i) {
			const int d = (number / div) % 10;
			div /= 10;
			sf::Sprite glyph(*font, sf::IntRect(sf::Vector2i(d * 16, 0), sf::Vector2i(16, 32)));
			glyph.setPosition({ x, cy - dh * 0.5f });
			glyph.setScale({ dw / 16.f, dh / 32.f });
			target.draw(glyph);
			x += dw;
		}
	};

	for (const QuestoBubble& b : m_questoBubbles) {
		if (b.scale <= 0.f) continue;
		sf::Sprite spr(bubbleTex);
		spr.setOrigin(origin);
		const sf::Vector2f pos{ b.x, b.y - 32.f * b.scale };
		spr.setPosition(pos);
		spr.setScale({ b.scale, b.scale });
		target.draw(spr);

		if (!inBounds(b.index)) continue;
		const bool covered = b.index < static_cast<int>(m_questoCover.size())
			&& m_questoCover[static_cast<size_t>(b.index)].getType() == Cave::Entity::Type::Questo;
		if (getEntityType(b.index) != Cave::Entity::Type::Questo && !covered)
			continue;
		const Cave::Entity::Base& quest = covered
			? m_questoCover[static_cast<size_t>(b.index)]
			: caveEntities[static_cast<size_t>(b.index)];
		const int kind = Cave::Entity::Questo::kind(quest);
		if (kind == Cave::Entity::Questo::KIND_NONE) continue;

		int primary = -1;
		int alternate = -1;
		if (kind == Cave::Entity::Questo::KIND_PETS)
			primary = Cave::Entity::Pet::FRAME_BASE;
		else {
			const unsigned char id = Cave::Data::getTileId(Cave::Entity::Questo::monster(quest));
			if (id != 0) {
				Cave::Entity::Base icon = Cave::Data::getTileEntity(static_cast<char>(id));
				icon.setAnimationFrame(0);
				primary = icon.getCurrentTextureIndex();
			}
			alternate = (kind == Cave::Entity::Questo::KIND_KILL)
				? Cave::Entity::Explosion::FRAME_BASE
				: Cave::Entity::TrapFull::FRAME_BASE;
		}
		const int shown = (alternate >= 0 && alt) ? alternate : primary;
		drawFrame(shown, pos.x - 32.f * b.scale, pos.y, b.scale);
		drawX(pos.x, pos.y, b.scale);
		drawNumber(Cave::Entity::Questo::remaining(quest), pos.x + 32.f * b.scale, pos.y, b.scale);
	}
}

void Cave::Map::updateFlipflop(const int& index) {
	if (editorIdle() || !inBounds(index)) return;
	if (getEntityType(index) != Cave::Entity::Type::Flipflop) return;
	bool explode = false;
	bool flipped = false;
	tickFlipflop(caveEntities[static_cast<size_t>(index)], false, explode, flipped);
	if (flipped)
		m_game->soundManager.play(Sound::Effect::Beat);
	if (explode)
		createExplosion(index);
}

void Cave::Map::updateCoveredFlipflops() {
	if (editorIdle()) return;
	if (!m_TickCounter.onTick()) return;
	const int n = width * height;
	for (int index = 0; index < n; ++index) {
		if (index >= static_cast<int>(m_coveredGate.size())) break;
		Cave::Entity::Base& covered = m_coveredGate[static_cast<size_t>(index)];
		if (covered.getType() != Cave::Entity::Type::Flipflop) continue;
		// The cell entity is the occupant. Closing onto it detonates.
		bool explode = false;
		bool flipped = false;
		tickFlipflop(covered, true, explode, flipped);
		if (flipped)
			m_game->soundManager.play(Sound::Effect::Beat);
		if (!explode) continue;
		m_coveredGate[static_cast<size_t>(index)] = Cave::Entity::Base();
		createExplosion(index);
	}
}

void Cave::Map::updateInactiveEntity(const std::vector<int> indicies) {
	for (int index : indicies) {
		if (getEntityUpdated(index)) continue;

		setEntityUpdated(index, true);
		Cave::Entity::Type type = getEntityType(index);
		switch (type) {
		case Cave::Entity::Type::Jim: updateJimIdle(index); updateEntityAnimation(index); break;
		case Cave::Entity::Type::Explosion: updateExplosion(index); break;
		case Cave::Entity::Type::PlantExplosion: updateTransientEntity(index, Cave::Entity::Space()); break;
		case Cave::Entity::Type::OreTransformation: updateTransientEntity(index, Cave::Entity::Diamond()); break;
		case Cave::Entity::Type::CaveGullExplosion: updateTransientEntity(index, Cave::Entity::Diamond()); break;
		case Cave::Entity::Type::ChaosExplosion: updateTransientEntity(index, Cave::Entity::Ruby()); break;
		case Cave::Entity::Type::SoulBulletExplosion: updateTransientEntity(index, Cave::Entity::Paragon()); break;
		case Cave::Entity::Type::PyrozoExplosion: updateTransientEntity(index, Cave::Entity::Pyrozo(Cave::Entity::Type::PyrozoExtinguished)); break;
		case Cave::Entity::Type::ViroExplosion: updateTransientEntity(index, Cave::Entity::Viro()); break;
		case Cave::Entity::Type::SingularityExplosion: updateSingularityExplosion(index); break;
		case Cave::Entity::Type::ExitDoorOpening: updateTransientEntity(index, Cave::Entity::ExitDoorOpen()); break;
		case Cave::Entity::Type::ExitDoorComplete: updateTransientEntity(index, Cave::Entity::ExitDoorFinished()); break;
		case Cave::Entity::Type::DetonatorTriggered: updateTransientEntity(index, Cave::Entity::DetonatorUsed()); break;
		case Cave::Entity::Type::BreakingFragileDiamond: updateTransientEntity(index, Cave::Entity::Space()); break;
		case Cave::Entity::Type::GallopEggPop: updateTransientEntity(index, Cave::Entity::Gallop()); break;
		case Cave::Entity::Type::MacowEggHatch: updateTransientEntity(index, Cave::Entity::Macow()); break;
		case Cave::Entity::Type::NebulaRegen: updateTransientEntity(index, Cave::Entity::Nebula()); break;
		case Cave::Entity::Type::MacowEggCook: updateMacowEggCook(index); break;
		case Cave::Entity::Type::CaterpillarChrysalize: updateCaterpillarChrysalize(index); break;
		case Cave::Entity::Type::ButterflyRelease: updateButterflyRelease(index); break;
		case Cave::Entity::Type::TrapFilling: updateTrapFilling(index); break;
		case Cave::Entity::Type::Puffer: updatePuffer(index); break;
		case Cave::Entity::Type::PufferBody: updatePufferBody(index); break;
		case Cave::Entity::Type::Charger: updateCharger(index); break;
		case Cave::Entity::Type::ChargerBody: updateChargerBody(index); break;
		case Cave::Entity::Type::Mole: updateMole(index); break;
		case Cave::Entity::Type::Sleeper: {
			// Editor preview (Pause): hold sleeper_sleep frame 0 — do not loop the strip.
			using S = Cave::Entity::Sleeper;
			Cave::Entity::Base& ent = caveEntities[static_cast<size_t>(index)];
			S::setMode(ent, S::MODE_SLEEPING);
			S::setSleepFrame(ent, 0);
			ent.setAnimation(S::sleepAnimation(0));
			ent.setAnimationFrame(0);
			break;
		}
		case Cave::Entity::Type::Flipflop: {
			// Editor preview: hold the solid first frame. Do not play the sheet.
			using F = Cave::Entity::Flipflop;
			Cave::Entity::Base& ent = caveEntities[static_cast<size_t>(index)];
			F::applySolid(ent);
			ent.spawnCredit = F::HOLD_TICKS;
			break;
		}
		case Cave::Entity::Type::Questo: {
			using Q = Cave::Entity::Questo;
			Cave::Entity::Base& ent = caveEntities[static_cast<size_t>(index)];
			Q::setMode(ent, Q::MODE_IDLE, false);
			ent.spawnCredit = Q::IDLE_WAIT;
			ent.targetIndex = 0;
			Q::showIdle(ent, 0);
			break;
		}
		default: if (!hasTrait(Cave::Entity::Trait::Immutable, index)) updateEntityAnimation(index); break;
		}
	}
	updateOverlayCosmics();
}

void Cave::Map::updateEntityDuringIntro(const std::vector<int> indicies) {
	updateFallableEntities(indicies);
	updateExpandingWalls(indicies);

	for (int index : indicies) {
		if (getEntityUpdated(index)) continue;

		setEntityUpdated(index, true);
		Cave::Entity::Type type = getEntityType(index);
		switch (type) {
		case Cave::Entity::Type::StartDoor: updateStartDoor(index); break;
		case Cave::Entity::Type::StartDoorOpen: updateStartDoorOpen(index); break;
		case Cave::Entity::Type::ExitDoor: break;
		case Cave::Entity::Type::Puffer: freezePufferIdle(index); break;
		case Cave::Entity::Type::PufferBody: updatePufferBody(index); break;
		case Cave::Entity::Type::Charger: updateCharger(index); break;
		case Cave::Entity::Type::ChargerBody: updateChargerBody(index); break;
		case Cave::Entity::Type::Mole: updateMole(index); break;
		default:
			auto it = m_entityUpdateMap.find(type);
			if (it != m_entityUpdateMap.end()) {
				it->second(index);
			}
			break;
		}
	}
	updateOverlayCosmics();
	m_introDelayOccurred = true;
	if (!m_editorPreview && m_state == Cave::State::Intro && !anyStartDoorPending()
		&& !m_game->isQuitConfirmOpen() && !m_game->onMainMenu()) {
		enterCavePlay();
	}
}

void Cave::Map::initEntityUpdateMaps() {
	m_entityUpdateMap[Cave::Entity::Type::Jim] = [this](int i) { updateJim(i); };
	m_entityUpdateMap[Cave::Entity::Type::StartDoor] = [this](int i) { updateStartDoor(i); };
	m_entityUpdateMap[Cave::Entity::Type::StartDoorOpen] = [this](int i) { updateStartDoorOpen(i); };

	m_entityUpdateMap[Cave::Entity::Type::ExitDoor] = [this](int i) { updateExitDoor(i); };
	m_entityUpdateMap[Cave::Entity::Type::Amoeba] = [this](int i) { updateAmoeba(i); };
	m_entityUpdateMap[Cave::Entity::Type::TimeBomb] = [this](int i) { updateTimeBomb(i); };
	m_entityUpdateMap[Cave::Entity::Type::TrapEmpty] = [this](int i) { updateTrapEmpty(i); };
	m_entityUpdateMap[Cave::Entity::Type::TrapFilling] = [this](int i) { updateTrapFilling(i); };
	m_entityUpdateMap[Cave::Entity::Type::TrapFull] = [this](int i) { updateTrapFull(i); };
	m_entityUpdateMap[Cave::Entity::Type::Plasma] = [this](int i) { updatePlasma(i); };
	m_entityUpdateMap[Cave::Entity::Type::Chum] = [this](int i) { updateChum(i); };
	m_entityUpdateMap[Cave::Entity::Type::Lava] = [this](int i) { updateLava(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fire] = [this](int i) { updateFire(i); };
	m_entityUpdateMap[Cave::Entity::Type::Landmine] = [this](int i) { updateLandmine(i); };
	m_entityUpdateMap[Cave::Entity::Type::Compressor] = [this](int i) { updateCompressor(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveMatriarch] = [this](int i) { updateHiveMatriarch(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveLarva] = [this](int i) { updateHiveLarva(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveServant] = [this](int i) { updateHiveServant(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveCollector] = [this](int i) { updateHiveCollector(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveHunter] = [this](int i) { updateHiveHunter(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveBuilder] = [this](int i) { updateHiveBuilder(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveGuard] = [this](int i) { updateHiveGuard(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveDigger] = [this](int i) { updateHiveDigger(i); };
	m_entityUpdateMap[Cave::Entity::Type::HiveTurn] = [this](int i) { updateHiveTurn(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fireball] = [this](int i) { updateFireball(i); };
	m_entityUpdateMap[Cave::Entity::Type::HorizontalWall] = [this](int i) { updateHorizontalWall(i); };
	m_entityUpdateMap[Cave::Entity::Type::VerticalWall] = [this](int i) { updateVerticalWall(i); };
	m_entityUpdateMap[Cave::Entity::Type::MagicWallActive] = [this](int i) { updateMagicWallActive(i); };
	m_entityUpdateMap[Cave::Entity::Type::MagicWallInactive] = [this](int i) { updateMagicWallInactive(i); };
	m_entityUpdateMap[Cave::Entity::Type::TNT] = [this](int i) { updateTNT(i); };
	m_entityUpdateMap[Cave::Entity::Type::DetonatorUsed] = [this](int i) { updateDetonatorUsed(i); };

	m_entityUpdateMap[Cave::Entity::Type::Protozo] = [this](int i) { updateProtoza(i); };
	m_entityUpdateMap[Cave::Entity::Type::Radiozo] = [this](int i) { updateRadiozo(i); };
	m_entityUpdateMap[Cave::Entity::Type::HeavenGull] = [this](int i) { updateHeavenGull(i); };
	m_entityUpdateMap[Cave::Entity::Type::Hydran] = [this](int i) { updateHydran(i); };
	m_entityUpdateMap[Cave::Entity::Type::Buoya] = [this](int i) { updateBuoya(i); };
	m_entityUpdateMap[Cave::Entity::Type::Pet] = [this](int i) { updatePet(i); };
	m_entityUpdateMap[Cave::Entity::Type::Flipflop] = [this](int i) { updateFlipflop(i); };
	m_entityUpdateMap[Cave::Entity::Type::Yeti] = [this](int i) { updateYeti(i); };
	m_entityUpdateMap[Cave::Entity::Type::Sleeper] = [this](int i) { updateSleeper(i); };
	m_entityUpdateMap[Cave::Entity::Type::SnowStorm] = [this](int i) { updateSnowStorm(i); };
	m_entityUpdateMap[Cave::Entity::Type::Pyrozo] = [this](int i) { updatePyrozo(i); };
	m_entityUpdateMap[Cave::Entity::Type::PyrozoExtinguished] = [this](int i) { updatePyrozo(i); };
	m_entityUpdateMap[Cave::Entity::Type::Blob] = [this](int i) { updateBlob(i); };
	m_entityUpdateMap[Cave::Entity::Type::Mole] = [this](int i) { updateMole(i); };
	m_entityUpdateMap[Cave::Entity::Type::Portal] = [this](int i) { updateEntityAnimation(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fan] = [this](int i) { updateEntityAnimation(i); };
	m_entityUpdateMap[Cave::Entity::Type::Angel] = [this](int i) { updateAngel(i); };
	m_entityUpdateMap[Cave::Entity::Type::Chaos] = [this](int i) { updateChaos(i); };
	m_entityUpdateMap[Cave::Entity::Type::CaveGull] = [this](int i) { updateCaveGull(i); };
	m_entityUpdateMap[Cave::Entity::Type::Predator] = [this](int i) { updatePredator(i); };
	m_entityUpdateMap[Cave::Entity::Type::Plankton] = [this](int i) { updatePlankton(i); };
	m_entityUpdateMap[Cave::Entity::Type::Macow] = [this](int i) { updateMacow(i); };
	m_entityUpdateMap[Cave::Entity::Type::MacowEgg] = [this](int i) { updateMacowEgg(i); };
	m_entityUpdateMap[Cave::Entity::Type::MacowEggHatch] = [this](int i) { updateTransientEntity(i, Cave::Entity::Macow()); };
	m_entityUpdateMap[Cave::Entity::Type::NebulaRegen] = [this](int i) { updateTransientEntity(i, Cave::Entity::Nebula()); };
	m_entityUpdateMap[Cave::Entity::Type::MacowEggCook] = [this](int i) { updateMacowEggCook(i); };
	m_entityUpdateMap[Cave::Entity::Type::MacowEggCooked] = [this](int i) { updateMacowEgg(i); };
	m_entityUpdateMap[Cave::Entity::Type::Moss] = [this](int i) { updateMoss(i); };
	m_entityUpdateMap[Cave::Entity::Type::Rose] = [this](int i) { updateRose(i); };
	m_entityUpdateMap[Cave::Entity::Type::RoseFly] = [this](int i) { updateRoseFly(i); };
	m_entityUpdateMap[Cave::Entity::Type::Caterpillar] = [this](int i) { updateCaterpillar(i); };
	m_entityUpdateMap[Cave::Entity::Type::CaterpillarChrysalize] = [this](int i) { updateCaterpillarChrysalize(i); };
	m_entityUpdateMap[Cave::Entity::Type::Chrysalis] = [this](int i) { updateChrysalis(i); };
	m_entityUpdateMap[Cave::Entity::Type::ButterflyRelease] = [this](int i) { updateButterflyRelease(i); };
	m_entityUpdateMap[Cave::Entity::Type::Butterfly] = [this](int i) { updateButterfly(i); };
	m_entityUpdateMap[Cave::Entity::Type::Jelly] = [this](int i) { updateJelly(i); };
	m_entityUpdateMap[Cave::Entity::Type::Singer] = [this](int i) { updateSinger(i); };
	m_entityUpdateMap[Cave::Entity::Type::Molder] = [this](int i) { updateMolder(i); };
	m_entityUpdateMap[Cave::Entity::Type::SoulBullet] = [this](int i) { updateSoulBullet(i); };
	m_entityUpdateMap[Cave::Entity::Type::Soul] = [this](int i) { updateSoul(i); };
	m_entityUpdateMap[Cave::Entity::Type::Funnel] = [this](int i) { updateFunnel(i); };
	m_entityUpdateMap[Cave::Entity::Type::FunnelCrazed] = [this](int i) { updateFunnelCrazed(i); };
	m_entityUpdateMap[Cave::Entity::Type::Mesmer] = [this](int i) { updateMesmer(i); };
	m_entityUpdateMap[Cave::Entity::Type::Zohal] = [this](int i) { updateZohal(i); };
	m_entityUpdateMap[Cave::Entity::Type::Sand] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Parasite] = [this](int i) { updateParasite(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fish] = [this](int i) { updateFish(i); };
	m_entityUpdateMap[Cave::Entity::Type::Coral] = [this](int i) { updateCoral(i); };
	m_entityUpdateMap[Cave::Entity::Type::CoralBud] = [this](int i) { updateCoralBud(i); };
	m_entityUpdateMap[Cave::Entity::Type::Genom] = [this](int i) { updateGenom(i); };
	m_entityUpdateMap[Cave::Entity::Type::GenomEgg] = [this](int i) { updateGenomEgg(i); };
	m_entityUpdateMap[Cave::Entity::Type::Mimic] = [this](int i) { updateMimic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Shade] = [this](int i) { updateShade(i); };
	m_entityUpdateMap[Cave::Entity::Type::Agent] = [this](int i) { updateAgent(i); };
	m_entityUpdateMap[Cave::Entity::Type::Puppeteer] = [this](int i) { updatePuppeteer(i); };
	m_entityUpdateMap[Cave::Entity::Type::Squipus] = [this](int i) { updateSquipus(i); };
	m_entityUpdateMap[Cave::Entity::Type::Patrol] = [this](int i) { updatePatrol(i); };
	m_entityUpdateMap[Cave::Entity::Type::Quasar] = [this](int i) { updateQuasar(i); };
	m_entityUpdateMap[Cave::Entity::Type::Sentinel] = [this](int i) { updateSentinel(i); };
	m_entityUpdateMap[Cave::Entity::Type::Viro] = [this](int i) { updateViro(i); };
	m_entityUpdateMap[Cave::Entity::Type::ViroExplosion] = [this](int i) { updateTransientEntity(i, Cave::Entity::Viro()); };
	m_entityUpdateMap[Cave::Entity::Type::Shelled] = [this](int i) { updateShelled(i); };
	m_entityUpdateMap[Cave::Entity::Type::Grouper] = [this](int i) { updateGrouper(i); };
	m_entityUpdateMap[Cave::Entity::Type::Hellgull] = [this](int i) { updateHellgull(i); };
	m_entityUpdateMap[Cave::Entity::Type::Worm] = [this](int i) { updateWorm(i); };
	m_entityUpdateMap[Cave::Entity::Type::WormBody] = [this](int i) { updateWormBody(i); };
	m_entityUpdateMap[Cave::Entity::Type::Spinner] = [this](int i) { updateSpinner(i); };
	m_entityUpdateMap[Cave::Entity::Type::Cilia] = [this](int i) { updateCilia(i); };
	m_entityUpdateMap[Cave::Entity::Type::Charia] = [this](int i) { updateCharia(i); };
	m_entityUpdateMap[Cave::Entity::Type::Eater] = [this](int i) { updateEater(i); };
	m_entityUpdateMap[Cave::Entity::Type::BoulderEater] = [this](int i) { updateBoulderEater(i); };
	m_entityUpdateMap[Cave::Entity::Type::HotBoulderEater] = [this](int i) { updateHotBoulderEater(i); };
	m_entityUpdateMap[Cave::Entity::Type::Aggressor] = [this](int i) { updateAggressor(i); };
	m_entityUpdateMap[Cave::Entity::Type::Tetrapus] = [this](int i) { updateTetrapus(i); };
	m_entityUpdateMap[Cave::Entity::Type::Binocule] = [this](int i) { updateBinocule(i); };
	m_entityUpdateMap[Cave::Entity::Type::Creep] = [this](int i) { updateCreep(i); };
	m_entityUpdateMap[Cave::Entity::Type::Sludg] = [this](int i) { updateSludg(i); };
	m_entityUpdateMap[Cave::Entity::Type::SaturatedSludg] = [this](int i) { updateSaturatedSludg(i); };
	m_entityUpdateMap[Cave::Entity::Type::Glutton] = [this](int i) { updateGlutton(i); };
	m_entityUpdateMap[Cave::Entity::Type::GallopQueen] = [this](int i) { updateGallopQueen(i); };
	m_entityUpdateMap[Cave::Entity::Type::GallopEgg] = [this](int i) { updateGallopEgg(i); };
	m_entityUpdateMap[Cave::Entity::Type::GallopEggPop] = [this](int i) { updateTransientEntity(i, Cave::Entity::Gallop()); };
	m_entityUpdateMap[Cave::Entity::Type::Gallop] = [this](int i) { updateGallop(i); };
	m_entityUpdateMap[Cave::Entity::Type::PegulNormo] = [this](int i) { updatePegul(i); };
	m_entityUpdateMap[Cave::Entity::Type::PegulFatto] = [this](int i) { updatePegul(i); };
	m_entityUpdateMap[Cave::Entity::Type::PegulTallo] = [this](int i) { updatePegul(i); };
	m_entityUpdateMap[Cave::Entity::Type::PegulBieye] = [this](int i) { updatePegul(i); };
	m_entityUpdateMap[Cave::Entity::Type::PegulTrieye] = [this](int i) { updatePegul(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fusion1] = [this](int i) { updateFusion(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fusion2] = [this](int i) { updateFusion(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fusion3] = [this](int i) { updateFusion(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fusion4] = [this](int i) { updateFusion(i); };
	m_entityUpdateMap[Cave::Entity::Type::Fusion5] = [this](int i) { updateFusion(i); };
	m_entityUpdateMap[Cave::Entity::Type::Singularity] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Ostia] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Murus] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Tera] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Vitus] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Adama] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Terminus] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Initia] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::Nihilus] = [this](int i) { updateCosmic(i); };
	m_entityUpdateMap[Cave::Entity::Type::SingularityExplosion] = [this](int i) { updateSingularityExplosion(i); };
	m_entityUpdateMap[Cave::Entity::Type::Gate] = [this](int i) { updateGate(i); };
	m_entityUpdateMap[Cave::Entity::Type::PrivateGate] = [this](int i) { updateGate(i); };
	m_entityUpdateMap[Cave::Entity::Type::Lock] = [this](int i) { updateLock(i); };
	m_entityUpdateMap[Cave::Entity::Type::Key] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::VaultButton] = [this](int i) { updateVaultButton(i); };
	m_entityUpdateMap[Cave::Entity::Type::Pyram] = [this](int i) { updatePyram(i); };
	m_entityUpdateMap[Cave::Entity::Type::Puffer] = [this](int i) { updatePuffer(i); };
	m_entityUpdateMap[Cave::Entity::Type::PufferBody] = [this](int i) { updatePufferBody(i); };
	m_entityUpdateMap[Cave::Entity::Type::Charger] = [this](int i) { updateCharger(i); };
	m_entityUpdateMap[Cave::Entity::Type::ChargerBody] = [this](int i) { updateChargerBody(i); };
	m_entityUpdateMap[Cave::Entity::Type::Well] = [this](int i) { updateWell(i); };

	m_entityUpdateMap[Cave::Entity::Type::Explosion] = [this](int i) { updateExplosion(i); };
	m_entityUpdateMap[Cave::Entity::Type::PlantExplosion] = [this](int i) { updateTransientEntity(i, Cave::Entity::Space()); };
	m_entityUpdateMap[Cave::Entity::Type::OreTransformation] = [this](int i) { updateTransientEntity(i, Cave::Entity::Diamond()); };
	m_entityUpdateMap[Cave::Entity::Type::CaveGullExplosion] = [this](int i) { updateTransientEntity(i, Cave::Entity::Diamond()); };
	m_entityUpdateMap[Cave::Entity::Type::ChaosExplosion] = [this](int i) { updateTransientEntity(i, Cave::Entity::Ruby()); };
	m_entityUpdateMap[Cave::Entity::Type::SoulBulletExplosion] = [this](int i) { updateTransientEntity(i, Cave::Entity::Paragon()); };
	m_entityUpdateMap[Cave::Entity::Type::PyrozoExplosion] = [this](int i) {
		updateTransientEntity(i, Cave::Entity::Pyrozo(Cave::Entity::Type::PyrozoExtinguished));
	};
	m_entityUpdateMap[Cave::Entity::Type::ExitDoorOpening] = [this](int i) { updateTransientEntity(i, Cave::Entity::ExitDoorOpen()); };
	m_entityUpdateMap[Cave::Entity::Type::ExitDoorComplete] = [this](int i) { updateTransientEntity(i, Cave::Entity::ExitDoorFinished()); };
	m_entityUpdateMap[Cave::Entity::Type::DetonatorTriggered] = [this](int i) { updateTransientEntity(i, Cave::Entity::DetonatorUsed()); };
	m_entityUpdateMap[Cave::Entity::Type::BreakingFragileDiamond] = [this](int i) { updateTransientEntity(i, Cave::Entity::Space()); };

	m_entityUpdateMap[Cave::Entity::Type::Diamond] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::FragileDiamond] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::HollowDiamond] = [this](int i) { updateFallableEntity(i); };
	// Floats in place — animate only, never fall.
	m_entityUpdateMap[Cave::Entity::Type::Paragon] = [this](int i) { updateEntityAnimation(i); };
	m_entityUpdateMap[Cave::Entity::Type::Ruby] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Spinel] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Hourglass] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Emerald] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Lapis] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Pyrobe] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Ore] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Boulder] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::MossyBoulder] = [this](int i) { updateMossyBoulder(i); };
	m_entityUpdateMap[Cave::Entity::Type::SnowBoulder] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::HotBoulder] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::HotBoulderCracked] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::MagicBoulder] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::Bomb] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::JimlinShipInactive] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::JimlinShipActive] = [this](int i) { updateJimlinShip(i); };
	m_entityUpdateMap[Cave::Entity::Type::KingShipInactive] = [this](int i) { updateFallableEntity(i); };
	m_entityUpdateMap[Cave::Entity::Type::KingShipActive] = [this](int i) { updateJimlinShip(i); };
	m_entityUpdateMap[Cave::Entity::Type::Jimlin1] = [this](int i) { updateJimlin(i); };
	m_entityUpdateMap[Cave::Entity::Type::Jimlin2] = [this](int i) { updateJimlin(i); };
	m_entityUpdateMap[Cave::Entity::Type::Jimlin3] = [this](int i) { updateJimlin(i); };
	m_entityUpdateMap[Cave::Entity::Type::Jimlin4] = [this](int i) { updateJimlin(i); };
	m_entityUpdateMap[Cave::Entity::Type::JimlinKing] = [this](int i) { updateJimlin(i); };
	m_entityUpdateMap[Cave::Entity::Type::JimlinBlock] = [this](int i) { updateJimlinBlock(i); };
}

void Cave::Map::update(Camera camera) {
	// Finish gravel digs from the previous tick so the last break-overlay frame can draw.
	if (!m_gravelClearPending.empty()) {
		for (int cell : m_gravelClearPending) {
			if (!inBounds(cell)) continue;
			if (getEntityType(cell) != Cave::Entity::Type::Gravel) continue;
			if (caveEntities[cell].extra < Cave::Entity::Gravel::DIG_TICKS) continue;
			setEntity(cell, Cave::Entity::Space());
		}
		m_gravelClearPending.clear();
	}

	const bool freezeLoadEnd = m_game->isQuitConfirmOpen() || m_game->onMainMenu();
	switch (m_state) {
	case Cave::State::Load:
		if (m_game->isGameCompleted() || m_game->isGameOver())
			break;
		// Handle loading tiles disappearing
		if (!freezeLoadEnd) {
			for (int index = 0; index < width * height; index++) {
				if (Utils::cosmeticRandom(0, std::max(m_loadRate - CAVE_LOAD_THTRESHOLD, 0)) == 0) m_loaded[index] = true;
			}
			// Enter Intro once uncover finishes — or resume at emerald checkpoint (skip door).
			if (m_loadRate > 0) m_loadRate--;
			else if (m_emeraldSkipIntro) {
				m_emeraldSkipIntro = false;
				m_cameraStartOverride = OUT_OF_BOUNDS_INDEX;
				m_state = Cave::State::Play;
				m_game->sendSignal(GameSignal::CaveCheckpointResume);
				m_snapCameraToJim = true;
			}
			else m_state = Cave::State::Intro;
		}
		break;
	case Cave::State::Play:
		// Handle game being paused
		if (!m_game->isQuitConfirmOpen() && m_game->inputSystem.wasPressed(Input::Action::Pause)) {
			m_state = Cave::State::Pause;
			if (!m_game->isGamePaused()) m_game->sendSignal(GameSignal::CavePause);
		}
		break;
	case Cave::State::Pause:
		// Handle game being unpaused
		if (!m_game->isQuitConfirmOpen() && m_game->inputSystem.wasPressed(Input::Action::Pause)) {
			m_state = Cave::State::Play;
			if (m_game->isGamePaused()) m_game->sendSignal(GameSignal::CaveUnpause);
		}
		break;
	case Cave::State::Pass:
		// Handle cave end once bonus points have been calculated and the cave timer has reached 0
		if (!freezeLoadEnd && (m_game->getTime() == 0 || m_game->unlimitedCaveTime()))
			m_state = Cave::State::End;
		break;
	case Cave::State::Fail:
		// Handle cave end when the player enters a confirm action
		if (!m_game->isQuitConfirmOpen() && m_game->inputSystem.isPressed(Input::Action::Confirm))
			m_state = Cave::State::End;
		break;
	case Cave::State::End:
		if (!freezeLoadEnd) {
			// Handle loading tiles covering the entity tiles
			if (m_loadRate < CAVE_LOAD_RATE - CAVE_UNLOAD_RATE) m_loadRate = CAVE_LOAD_RATE - CAVE_UNLOAD_RATE;
			for (int index = 0; index < width * height; index++) {
				if (Utils::cosmeticRandom(m_loadRate, CAVE_LOAD_RATE) == CAVE_LOAD_RATE) m_loaded[index] = false;
			}
			// Enter the Load state once the unloading has finished
			if (m_loadRate < CAVE_LOAD_RATE) m_loadRate++;
			else if (m_game->onCavePass() && m_game->getCaveNumber() == m_game->getCaveCount()) {
				clearEmeraldCheckpoint();
				m_game->sendSignal(GameSignal::GameCompleted);
			}
			else {
				// Pass advances caves; Fail may emerald-respawn. Never keep a checkpoint armed across a clear.
				if (m_game->onCavePass())
					clearEmeraldCheckpoint();
				m_reset = true;
				m_state = Cave::State::Load;
				m_game->sendSignal(GameSignal::CaveLoad);
			}
		}
		break;
	default:
		break;
	}

	if (m_editorSimulate) {
		m_state = Cave::State::Play;
		if (!m_loaded.empty())
			std::fill(m_loaded.begin(), m_loaded.end(), true);
	}

	if (!m_editorPreview && m_game->inputSystem.wasPressed(Input::Action::Quit) && m_state != Cave::State::Exit) {
		if (m_game->isQuitConfirmOpen())
			m_game->sendSignal(GameSignal::CloseQuitConfirm);
		else
			m_game->sendSignal(GameSignal::OpenQuitConfirm);
	}

	if (!m_editorPreview && m_game->isQuitConfirmOpen() && m_state == Cave::State::Play)
		m_state = Cave::State::Pause;
	if (!m_editorPreview && !m_game->isQuitConfirmOpen() && !m_game->isGamePaused() && m_state == Cave::State::Pause)
		m_state = Cave::State::Play;

	// Cave entities are updated every tick
	std::vector<int> indicies = preUpdateCaveEntities();
	if (m_TickCounter.onTick()) {
		const bool syncing = m_game->isMultiplayer()
			&& m_state != Cave::State::Load
			&& m_state != Cave::State::End;
		if (!syncing || m_game->consumeSimTick())
			updateCaveEntities(indicies);
	}
	else {
		if (m_cosmicGenesis
			&& (m_state == Cave::State::Play || m_state == Cave::State::Pass || m_state == Cave::State::Fail)) {
			updateOverlayCosmics();
			advanceCosmicGenesis();
		}
		if ((globalCounter % 4) == 0) {
			updatePyramChaseHalfTick();
			updateParasiteChaseHalfTick();
			updateViroChaseHalfTick();
		}
	}

	if (editorIdle()) {
		m_questoBubbles.clear();
		for (int i = 0; i < static_cast<int>(m_questoCover.size()) && i < width * height; ++i) {
			if (m_questoCover[static_cast<size_t>(i)].getType() != Cave::Entity::Type::Questo)
				continue;
			if (getEntityType(i) != Cave::Entity::Type::Questo)
				caveEntities[static_cast<size_t>(i)] = m_questoCover[static_cast<size_t>(i)];
			m_questoCover[static_cast<size_t>(i)] = Cave::Entity::Base();
		}
	}
	else if (m_state == Cave::State::Play)
		updateQuestos();

	if (m_state == Cave::State::Play && m_jimInvincibleFrames > 0) {
		m_jimInvincibleFrames--;
	}
	if (m_state == Cave::State::Play && m_jimPyrobeFrames > 0) {
		m_jimPyrobeFrames--;
	}
	if (m_state == Cave::State::Play && m_jimLapisFrames > 0) {
		m_jimLapisFrames--;
	}
	updateJimMagmaOverheat();
	updateJimSnowFreeze();
	updateJimlinClimate();
	updateImpactFreeze();
	if (Utils::TickCounter::onTick()) {
		updateNebulaRegenPending();
		if (!editorIdle() && (m_state == Cave::State::Play || m_state == Cave::State::Pass))
			updateElixirSoulSpawns();
	}
	updateJimBreath();
	updateJimParasiteInfestation();
	updateViroInfections();
	if (m_state == Cave::State::Play) {
		for (int i = 0; i < Net::MaxPlayers; ++i) {
			if (m_playerInvincible[static_cast<size_t>(i)] > 0)
				m_playerInvincible[static_cast<size_t>(i)]--;
			if (m_playerPyrobe[static_cast<size_t>(i)] > 0)
				m_playerPyrobe[static_cast<size_t>(i)]--;
			if (m_playerLapis[static_cast<size_t>(i)] > 0)
				m_playerLapis[static_cast<size_t>(i)]--;
		}
		const int local = m_game->mpLocalId();
		if (local >= 0 && local < Net::MaxPlayers) {
			m_jimInvincibleFrames = m_playerInvincible[static_cast<size_t>(local)];
			m_jimPyrobeFrames = m_playerPyrobe[static_cast<size_t>(local)];
			m_jimLapisFrames = m_playerLapis[static_cast<size_t>(local)];
		}
	}

	// Visible tiles are rebuilt by the game/editor loop after the camera moves,
	// so we don't pay for a full vertex rebuild twice per logic step.
}

void Cave::Map::updateVisibleTiles(Camera camera) {
	sf::Vector2f viewOrigin = camera.getCenter() - camera.getSize() / 2.f;
	viewOrigin.x = std::floor(viewOrigin.x + 1e-4f);
	viewOrigin.y = std::floor(viewOrigin.y + 1e-4f);

	int tilesX = static_cast<int>(camera.getSize().x / 32) + 2;
	int tilesY = static_cast<int>(camera.getSize().y / 32) + 2;

	int min_x = std::min(std::max(static_cast<int>(viewOrigin.x / 32) - 1, 0), width);
	int max_x = std::min(min_x + tilesX, width);

	int min_y = std::min(std::max(static_cast<int>(viewOrigin.y / 32) - 1, 0), height);
	int max_y = std::min(min_y + tilesY, height);

	std::vector<Cave::Entity::Base> entities;

	// Alpha 1 flags tint.frag to skip cave HSL so buff colors ignore level filters.
	sf::Color jimTint = sf::Color::White;
	if (isJimInvincible()) {
		const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(m_jimInvincibleFrames) * 0.28f);
		const unsigned char glow = static_cast<unsigned char>(170 + 85 * pulse);
		jimTint = sf::Color(glow, glow, glow, 1);
	}
	else if (isJimPyrobe()) {
		const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(m_jimPyrobeFrames) * 0.28f);
		const unsigned char glow = static_cast<unsigned char>(140 + 80 * pulse);
		jimTint = sf::Color(255, glow, 40, 1);
	}

	if (m_state == Cave::State::Load) {
		std::vector<bool> loaded;
		for (int y = min_y; y < max_y; ++y) {
			for (int x = min_x; x < max_x; ++x) {
				loaded.push_back(m_loaded[y * width + x]);
			}
		}
		m_loadingTileRenderer.updateLoadingTexture(loaded, { 0, 0 },
			sf::IntRect({ min_x, min_y }, { max_x - min_x, max_y - min_y }));
	}
	else if (m_state == Cave::State::End) {
		std::vector<bool> loaded;
		for (int y = min_y; y < max_y; ++y) {
			for (int x = min_x; x < max_x; ++x) {
				loaded.push_back(m_loaded[y * width + x]);
			}
		}
		m_loadingTileRenderer.updateLoadingTexture(loaded, { 0, 0 },
			sf::IntRect({ min_x, min_y }, { max_x - min_x, max_y - min_y }));
	}

	m_waterDraws.clear();
	m_flipflopDraws.clear();
	m_shaleDraws.clear();
	m_lavaDraws.clear();
	m_nebulaDraws.clear();
	m_elixirDraws.clear();
	m_elixirSurfaceDraws.clear();
	m_soulFormDraws.clear();
	m_gateDraws.clear();
	m_coralBudDraws.clear();
	m_coralBudFreeDraws.clear();
	m_coralDraws.clear();
	m_trapMonsterDraws.clear();
	m_trapCageDraws.clear();
	m_trapOpenDraws.clear();
	m_gravelBreakDraws.clear();
	m_quasarBodyDraws.clear();
	m_quasarBeamDraws.clear();
	m_quasarBeamWaves.clear();
	m_sentinelWaveFx.clear();
	m_zohalBoulderWaveFx.clear();
	m_soulSuckWaveFx.clear();
	m_sentinelBubbleDraws.clear();
	m_viroInfestDraws.clear();
	m_agentWaveCenters.clear();
	m_puppeteerWaveCenters.clear();
	// Every aggro Agent (past grace) contributes a centre; Game/Editor batch them into the shader.
	// Centres track into/push slide offsets so the wave rides the sprite, not the tile.
	{
		using A = Cave::Entity::Agent;
		using P = Cave::Entity::Puppeteer;
		using S = Cave::Entity::Sentinel;
		using B = Cave::Entity::Boulder;
		using F = Cave::Entity::Funnel;
		using Soul = Cave::Entity::Soul;
		auto slidingCenter = [](int cell, int mapW, const Cave::Entity::Base& ent) {
			const int ax = cell % mapW;
			const int ay = cell / mapW;
			float cx = static_cast<float>(ax * 32 + 16);
			float cy = static_cast<float>(ay * 32 + 16);
			if (ent.isIntoTransition() || ent.isPushTransition()) {
				const int disp = ent.getTransitionDisplacement();
				switch (ent.getTransitionDirection()) {
				case Cave::Entity::Direction::RIGHT:
					cx += static_cast<float>(disp - 32);
					break;
				case Cave::Entity::Direction::LEFT:
					cx += static_cast<float>(32 - disp);
					break;
				case Cave::Entity::Direction::DOWN:
					cy += static_cast<float>(disp - 32);
					break;
				case Cave::Entity::Direction::UP:
					cy += static_cast<float>(32 - disp);
					break;
				default:
					break;
				}
			}
			return sf::Vector2f{ cx, cy };
		};
		for (int i = 0; i < width * height; ++i) {
			Cave::Entity::Base& ent = caveEntities[static_cast<size_t>(i)];
			if (A::isAggroWaving(ent) && !P::isUnderPossess(ent))
				m_agentWaveCenters.push_back(slidingCenter(i, width, ent));
			if (P::isPossessWaving(ent))
				m_puppeteerWaveCenters.push_back(slidingCenter(i, width, ent));
			if (S::isPulsing(ent)) {
				SentinelWaveFx fx;
				fx.origin = slidingCenter(i, width, ent);
				// Sub-tick smooth age from pulse start frame (targetIndex).
				const float totalFrames = static_cast<float>(
					S::WAVE_TICKS * S::FRAMES_PER_TICK);
				const int start = ent.targetIndex;
				float age = 0.f;
				if (start >= 0 && totalFrames > 0.f) {
					age = static_cast<float>(
						static_cast<int>(globalCounter) - start) / totalFrames;
				}
				else {
					age = static_cast<float>(ent.extra) / static_cast<float>(S::WAVE_TICKS);
				}
				fx.age = std::clamp(age, 0.f, 1.f);
				m_sentinelWaveFx.push_back(fx);
			}
			if (B::isZohalMarked(ent)) {
				const float totalFrames = static_cast<float>(B::WAVE_FRAMES);
				auto waveAge = [&](int startFrame) {
					if (startFrame < 0 || totalFrames <= 0.f) return 0.f;
					return static_cast<float>(
						static_cast<int>(globalCounter) - startFrame) / totalFrames;
				};
				auto settled = [&]() {
					return !ent.falling && !ent.airborne && !ent.fallPending
						&& ent.isFullyInTile();
				};

				if (B::isZohalReleaseWaving(ent)) {
					const float age = waveAge(ent.targetIndex);
					if (age >= 1.f) {
						if (settled()) {
							B::startZohalShrinkWave(
								ent, static_cast<int>(globalCounter));
							if (m_game)
								m_game->soundManager.play(Sound::Effect::Plasma);
						}
						else
							B::markZohalLaid(ent);
					}
					else {
						ZohalBoulderWaveFx fx;
						fx.origin = slidingCenter(i, width, ent);
						fx.age = std::clamp(age, 0.f, 1.f);
						fx.mode = 0;
						m_zohalBoulderWaveFx.push_back(fx);
					}
				}

				if (ent.spawnCredit == B::WAVE_LAID && settled()) {
					B::startZohalShrinkWave(
						ent, static_cast<int>(globalCounter));
					if (m_game)
						m_game->soundManager.play(Sound::Effect::Plasma);
				}

				if (B::isZohalShrinkWaving(ent)) {
					const int start = ent.targetIndex;
					const float age = waveAge(start);
					const sf::Vector2f origin = slidingCenter(i, width, ent);
					if (age >= 1.f) {
						ent.spawnCredit = 0;
						ent.targetIndex = -1;
					}
					else if (age >= B::SHRINK_REMOVE_AGE) {
						// Mid-effect: orphan the remaining shrink wave, remove rock.
						ZohalOrphanWave orphan;
						orphan.origin = origin;
						orphan.startFrame = start;
						orphan.mode = 1;
						m_zohalOrphanWaves.push_back(orphan);
						setEntity(i, Cave::Entity::Space());
					}
					else {
						ZohalBoulderWaveFx fx;
						fx.origin = origin;
						fx.age = std::clamp(age, 0.f, 1.f);
						fx.mode = 1;
						m_zohalBoulderWaveFx.push_back(fx);
					}
				}
			}
			// SoulBullet convert ripple only (chase wave is buried-under-tiles only).
			if (ent.getType() == Cave::Entity::Type::SoulBullet) {
				using SB = Cave::Entity::SoulBullet;
				if (SB::mode(ent) == SB::MODE_CONVERT && SB::hasWave(ent)) {
					const int start = SB::waveStart(ent);
					const float total = static_cast<float>(SB::WAVE_FRAMES);
					float age = 0.f;
					if (start >= 0 && total > 0.f) {
						age = static_cast<float>(
							static_cast<int>(globalCounter) - start) / total;
					}
					if (age >= 0.f && age < 1.f) {
						SoulSuckWaveFx fx;
						fx.origin = slidingCenter(i, width, ent);
						fx.age = std::clamp(age, 0.f, 1.f);
						fx.mode = 0;
						m_soulSuckWaveFx.push_back(fx);
					}
				}
			}
			// Wet Paragon (and forming SoulBullet→Paragon bursts): subtler center-tile distort.
			if ((ent.getType() == Cave::Entity::Type::Paragon
					|| ent.getType() == Cave::Entity::Type::SoulBulletExplosion)
				&& isWaterCell(i)) {
				using P = Cave::Entity::Paragon;
				if (P::WATER_WAVE_FRAMES > 0) {
					SoulSuckWaveFx fx;
					fx.origin = slidingCenter(i, width, ent);
					// slidingCenter is mid-tile (+16); put the ring 10px from the top.
					fx.origin.y += P::WATER_WAVE_CENTER_FROM_TOP - 16.f;
					fx.mode = P::WATER_WAVE_MODE;
					fx.age = static_cast<float>(
						static_cast<int>(globalCounter) % P::WATER_WAVE_FRAMES)
						/ static_cast<float>(P::WATER_WAVE_FRAMES);
					if (fx.age < 0.001f) fx.age = 0.001f;
					m_soulSuckWaveFx.push_back(fx);
				}
			}
			// Funnel soul-suck ripple (~0.2s): starts a little before absorb and
			// ends when the Soul finishes sliding under the Funnel.
			if (ent.getType() == Cave::Entity::Type::Funnel && F::hasSoulWave(ent)) {
				const int start = F::soulWaveStart(ent);
				const float total = static_cast<float>(F::SOUL_WAVE_FRAMES);
				float age = 0.f;
				if (start >= 0 && total > 0.f) {
					age = static_cast<float>(
						static_cast<int>(globalCounter) - start) / total;
				}
				if (age >= 1.f) {
					F::clearSoulWave(ent);
				}
				else if (age >= 0.f) {
					sf::Vector2f origin = slidingCenter(i, width, ent);
					const bool absorbingSoul = F::mode(ent) == F::MODE_ABSORB
						&& ent.isIntoTransition()
						&& Soul::isSoulTexture(ent.getPreviousTextureIndex());
					if (!absorbingSoul) {
						// Pre-absorb: ride the incoming Soul that is targeting us.
						int bestSoul = OUT_OF_BOUNDS_INDEX;
						int bestDist = 0x7fffffff;
						const int fxx = i % width;
						const int fyy = i / width;
						for (int dy = -F::SUCK_RADIUS; dy <= F::SUCK_RADIUS; ++dy) {
							for (int dx = -F::SUCK_RADIUS; dx <= F::SUCK_RADIUS; ++dx) {
								if (dx == 0 && dy == 0) continue;
								const int x = fxx + dx;
								const int y = fyy + dy;
								if (x < 0 || y < 0 || x >= width || y >= height) continue;
								const int soulCell = y * width + x;
								if (getEntityType(soulCell) != Cave::Entity::Type::Soul)
									continue;
								const Cave::Entity::Base& soul =
									caveEntities[static_cast<size_t>(soulCell)];
								if (Soul::isForming(soul)) continue;
								int nearestFunnel = OUT_OF_BOUNDS_INDEX;
								int nearestDist = 0x7fffffff;
								const int sx = soulCell % width;
								const int sy = soulCell / width;
								for (int sdy = -F::SUCK_RADIUS; sdy <= F::SUCK_RADIUS; ++sdy) {
									for (int sdx = -F::SUCK_RADIUS; sdx <= F::SUCK_RADIUS; ++sdx) {
										if (sdx == 0 && sdy == 0) continue;
										const int tx = sx + sdx;
										const int ty = sy + sdy;
										if (tx < 0 || ty < 0 || tx >= width || ty >= height)
											continue;
										const int cell = ty * width + tx;
										if (getEntityType(cell) != Cave::Entity::Type::Funnel)
											continue;
										const int m = F::mode(
											caveEntities[static_cast<size_t>(cell)]);
										if (m == F::MODE_ABSORB || m == F::MODE_BECOME_CRAZED)
											continue;
										const int adx = sdx < 0 ? -sdx : sdx;
										const int ady = sdy < 0 ? -sdy : sdy;
										const int dist = adx > ady ? adx : ady;
										if (dist < nearestDist) {
											nearestDist = dist;
											nearestFunnel = cell;
										}
									}
								}
								if (nearestFunnel != i) continue;
								const int adx = dx < 0 ? -dx : dx;
								const int ady = dy < 0 ? -dy : dy;
								const int dist = adx > ady ? adx : ady;
								if (dist < bestDist) {
									bestDist = dist;
									bestSoul = soulCell;
								}
							}
						}
						if (inBounds(bestSoul)) {
							origin = slidingCenter(bestSoul, width,
								caveEntities[static_cast<size_t>(bestSoul)]);
						}
					}
					SoulSuckWaveFx fx;
					fx.origin = origin;
					fx.age = std::clamp(age, 0.f, 1.f);
					fx.mode = 0;
					m_soulSuckWaveFx.push_back(fx);
				}
			}
			if (S::hasBubble(ent)) {
				int local = 0;
				switch (ent.sentinelBubble) {
				case S::BUBBLE_INTRO:
					local = std::clamp(ent.sentinelBubbleTicks, 0, S::BUBBLE_COUNT - 1);
					break;
				case S::BUBBLE_HOLD:
					local = S::BUBBLE_COUNT - 1;
					break;
				case S::BUBBLE_OUTRO:
					local = std::clamp(
						S::BUBBLE_COUNT - 1 - ent.sentinelBubbleTicks, 0, S::BUBBLE_COUNT - 1);
					break;
				default:
					break;
				}
				const int bx = i % width;
				const int by = i / width;
				float px = static_cast<float>(bx * 32);
				float py = static_cast<float>(by * 32);
				if (ent.isIntoTransition() || ent.isPushTransition()) {
					const int disp = ent.getTransitionDisplacement();
					switch (ent.getTransitionDirection()) {
					case Cave::Entity::Direction::RIGHT: px += static_cast<float>(disp - 32); break;
					case Cave::Entity::Direction::LEFT:  px += static_cast<float>(32 - disp); break;
					case Cave::Entity::Direction::DOWN:  py += static_cast<float>(disp - 32); break;
					case Cave::Entity::Direction::UP:    py += static_cast<float>(32 - disp); break;
					default: break;
					}
				}
				m_sentinelBubbleDraws.push_back(WaterDraw{
					px, py, S::bubbleTexture(local)
				});
			}
			if (ent.viroInfectFrames > 0 && ent.viroInfestOverlay >= 0) {
				using V = Cave::Entity::Viro;
				// One sheet frame per game tick; strip plays once then vanishes.
				const int elapsed = V::INFECT_FRAMES - ent.viroInfectFrames;
				const int local = elapsed / V::FRAMES_PER_TICK;
				if (local < V::INFEST_COUNT) {
					const int bx = i % width;
					const int by = i / width;
					float px = static_cast<float>(bx * 32);
					float py = static_cast<float>(by * 32);
					if (ent.isIntoTransition() || ent.isPushTransition()) {
						const int disp = ent.getTransitionDisplacement();
						switch (ent.getTransitionDirection()) {
						case Cave::Entity::Direction::RIGHT: px += static_cast<float>(disp - 32); break;
						case Cave::Entity::Direction::LEFT:  px += static_cast<float>(32 - disp); break;
						case Cave::Entity::Direction::DOWN:  py += static_cast<float>(disp - 32); break;
						case Cave::Entity::Direction::UP:    py += static_cast<float>(32 - disp); break;
						default: break;
						}
					}
					m_viroInfestDraws.push_back(WaterDraw{
						px, py, V::infestTexture(local)
					});
				}
			}
		}
		// Buried SoulBullets under solids / water-logged hosts: looping chase wave.
		// Open Water is occupied like other monsters (no bury → no chase wave).
		{
			using SB = Cave::Entity::SoulBullet;
			ensureSoulBulletUnder();
			for (int i = 0; i < width * height; ++i) {
				if (i >= static_cast<int>(m_soulBulletUnder.size())) break;
				Cave::Entity::Base& under = m_soulBulletUnder[static_cast<size_t>(i)];
				if (under.getType() != Cave::Entity::Type::SoulBullet) continue;
				if (SB::mode(under) == SB::MODE_CONVERT) continue;
				if (SB::WAVE_FRAMES <= 0) continue;
				SoulSuckWaveFx fx;
				fx.origin = slidingCenter(i, width, under);
				fx.mode = 0;
				fx.age = static_cast<float>(
					static_cast<int>(globalCounter) % SB::WAVE_FRAMES)
					/ static_cast<float>(SB::WAVE_FRAMES);
				if (fx.age < 0.001f) fx.age = 0.001f;
				m_soulSuckWaveFx.push_back(fx);
			}
		}
		// Finish shrink waves after the boulder was removed mid-effect.
		{
			using B = Cave::Entity::Boulder;
			const float totalFrames = static_cast<float>(B::WAVE_FRAMES);
			std::vector<ZohalOrphanWave> keep;
			keep.reserve(m_zohalOrphanWaves.size());
			for (const ZohalOrphanWave& orphan : m_zohalOrphanWaves) {
				float age = 0.f;
				if (orphan.startFrame >= 0 && totalFrames > 0.f) {
					age = static_cast<float>(
						static_cast<int>(globalCounter) - orphan.startFrame)
						/ totalFrames;
				}
				if (age >= 1.f)
					continue;
				ZohalBoulderWaveFx fx;
				fx.origin = orphan.origin;
				fx.age = std::clamp(age, 0.f, 1.f);
				fx.mode = orphan.mode;
				m_zohalBoulderWaveFx.push_back(fx);
				keep.push_back(orphan);
			}
			m_zohalOrphanWaves.swap(keep);
		}
	}
	ensureCosmicUnder();
	{
		const size_t n = static_cast<size_t>(width * height);
		if (m_trapSlideUnder.size() != n)
			m_trapSlideUnder.assign(n, FullTrapPayload{});
		for (size_t i = 0; i < n; ++i) {
			const Cave::Entity::Base& e = caveEntities[i];
			if (!e.isIntoTransition() && !e.isPushTransition())
				m_trapSlideUnder[i] = FullTrapPayload{};
		}
	}
	auto isCoralFrame = [](int tex) {
		using C = Cave::Entity::Coral;
		return tex >= C::FRAME_BASE && tex < C::FRAME_BASE + C::FRAME_COUNT;
	};
	auto isCoralBudFrame = [](int tex) {
		using B = Cave::Entity::CoralBud;
		return tex >= B::FRAME_BASE && tex < B::FRAME_BASE + B::FRAME_COUNT;
	};
	auto isTrapCageFrame = [](int tex) {
		using F = Cave::Entity::TrapFilling;
		using T = Cave::Entity::TrapFull;
		return (tex >= F::FRAME_BASE && tex < F::FRAME_BASE + F::FRAME_COUNT)
			|| (tex >= T::FRAME_BASE && tex < T::FRAME_BASE + T::FRAME_COUNT);
	};
	auto isTrapCageType = [](Cave::Entity::Type t) {
		return t == Cave::Entity::Type::TrapFilling
			|| t == Cave::Entity::Type::TrapFull;
	};
	// Ephemeral underlay: lock anim phase to the global 8 Hz tick (not a fresh random start).
	// Fish keeps its captured facing and plays the move/idle strip; Genom keeps look layers.
	auto makeTrapContainedVisual = [this](int containedRaw, int look,
		Cave::Entity::Direction facing) {
		const auto contained = static_cast<Cave::Entity::Type>(containedRaw);
		Cave::Entity::Base under = monsterFromType(
			Cave::Entity::isTrapCapturable(contained)
				? contained
				: Cave::Entity::Type::Protozo);
		if (under.getType() == Cave::Entity::Type::Genom
			&& (look & Cave::Entity::Genom::LOOK_VALID) != 0)
			under.spawnCredit = look;
		if (under.getType() == Cave::Entity::Type::Fish) {
			if ((look & Cave::Entity::Fish::LOOK_VALID) != 0)
				under.spawnCredit = look;
			Cave::Entity::Direction dir = facing;
			if (dir != Cave::Entity::Direction::LEFT
				&& dir != Cave::Entity::Direction::RIGHT)
				dir = Cave::Entity::Direction::RIGHT;
			under.direction = dir;
			under.setAnimation(Cave::Entity::Fish::moveAnimation(dir));
		}
		under.clearTransition();
		const int n = static_cast<int>(under.animation().frames.size());
		if (n > 0)
			under.setAnimationFrame(Utils::TickCounter(n).tickCount());
		return under;
	};
	// Cropped restamp so coral/bud slides stay inside their cell (no black full-tile
	// covering Jim while he pushes). Away ghosts use previous; live tiles use current.
	auto pushCropped = [](std::vector<WaterDraw>& out, float cellX, float cellY, int tex,
		const sf::IntRect& ep, const sf::IntRect& tp,
		sf::Color tint = sf::Color::White) {
		if (tex == Cave::Entity::NO_TEXTURE_INDEX) return;
		if (ep.size.x <= 0 || ep.size.y <= 0) return;
		WaterDraw d;
		d.x = cellX;
		d.y = cellY;
		d.frame = tex;
		d.ox = ep.position.x;
		d.oy = ep.position.y;
		d.ow = ep.size.x;
		d.oh = ep.size.y;
		d.tox = tp.position.x;
		d.toy = tp.position.y;
		d.tow = tp.size.x;
		d.toh = tp.size.y;
		d.tint = tint;
		out.push_back(d);
	};
	auto pushFull = [](std::vector<WaterDraw>& out, float cellX, float cellY, int tex) {
		if (tex == Cave::Entity::NO_TEXTURE_INDEX) return;
		out.push_back(WaterDraw{ cellX, cellY, tex });
	};
	// Free buds use a full-tile slide (not into-crops) — bud frames have opaque black
	// backgrounds, so wedge crops leave a black seam when leaving coral / rising.
	auto slidePos = [](int cx, int cy, const Cave::Entity::Base& ent) {
		float px = static_cast<float>(cx * 32);
		float py = static_cast<float>(cy * 32);
		if (!ent.isTransitioning()) return std::pair<float, float>{ px, py };
		const int disp = ent.getTransitionDisplacement();
		switch (ent.getTransitionDirection()) {
		case Cave::Entity::Direction::RIGHT: px = static_cast<float>(cx * 32 + disp - 32); break;
		case Cave::Entity::Direction::LEFT:  px = static_cast<float>(cx * 32 + 32 - disp); break;
		case Cave::Entity::Direction::DOWN:  py = static_cast<float>(cy * 32 + disp - 32); break;
		case Cave::Entity::Direction::UP:    py = static_cast<float>(cy * 32 + 32 - disp); break;
		default: break;
		}
		return std::pair<float, float>{ px, py };
	};
	for (int y = min_y; y < max_y; ++y) {
		for (int x = min_x; x < max_x; ++x) {
			const int index = y * width + x;
			const Cave::Entity::Base& cell = caveEntities[static_cast<size_t>(index)];
			const bool cellIsGate = cell.getType() == Cave::Entity::Type::Gate
				|| cell.getType() == Cave::Entity::Type::PrivateGate;
			const bool cellIsLock = cell.getType() == Cave::Entity::Type::Lock;
			// Gates / Locks leave the tile layer and restamp after water (no wave FX).
			const bool cellAboveWaterStamp = cellIsGate || cellIsLock;
			const bool cellIsCoral = cell.getType() == Cave::Entity::Type::Coral;
			const bool cellIsCoralBud = cell.getType() == Cave::Entity::Type::CoralBud;
			const bool cellIsTrapCage = isTrapCageType(cell.getType());
			const bool wet = isWaterCell(index);
			const bool coralBudUnder = cellIsCoral
				&& index < static_cast<int>(m_cosmicOver.size())
				&& m_cosmicOver[static_cast<size_t>(index)].getType()
					== Cave::Entity::Type::CoralBud;
			// Only vacated floor cells are coral/bud ghosts. Jim's push transition keeps
			// coral as previous — that must NOT strip Jim out of the tile layer.
			const bool coralFloor = cell.getType() == Cave::Entity::Type::Space
				|| cell.getType() == Cave::Entity::Type::Water
				|| cellAboveWaterStamp;
			const bool coralAwayGhost =
				!cellIsCoral
				&& coralFloor
				&& (cell.isAwayTransition() || cell.isPushTransition())
				&& isCoralFrame(cell.getPreviousTextureIndex());
			const bool coralBudAwayGhost =
				!cellIsCoralBud
				&& coralFloor
				&& (cell.isAwayTransition() || cell.isPushTransition())
				&& isCoralBudFrame(cell.getPreviousTextureIndex());
			const bool trapCageAwayGhost =
				!cellIsTrapCage
				&& coralFloor
				&& (cell.isAwayTransition() || cell.isPushTransition())
				&& isTrapCageFrame(cell.getPreviousTextureIndex());
			// Coral stack: Space → [bud] → coral → water (coral restamped, including falls).
			// Free buds: Space floor + restamp under water (no Space into-wedge black seam).
			// Never draw water textures in the tile layer (avoids surface-frame slide wedges).
			// Away-slides keep the leaving entity ghost on a Space current; overlay paints water.
			// Gates / Locks always leave the tile layer and restamp after water so
			// transparent open frames show Space / water behind them, and so water
			// wave FX (skipped via the mask) cannot distort them.
			// Trap cages: Space floor + overlays that share the cage's slide crops so the
			// contained monster stays glued during falls (same idea as TrapOpen layering).
			const float cellX = static_cast<float>(x * 32);
			const float cellY = static_cast<float>(y * 32);
			const int prevTex = cell.getPreviousTextureIndex();
			auto pushTrapCageStack = [&](const Cave::Entity::Base& geom,
				const Cave::Entity::Base& under, bool previous) {
				const sf::IntRect ep = previous ? geom.getPreviousPosition() : geom.getCurrentPosition();
				const sf::IntRect tp = previous ? geom.getPreviousTextureCoords() : geom.getCurrentTextureCoords();
				const int cageTex = previous ? geom.getPreviousTextureIndex() : geom.getCurrentTextureIndex();
				if (under.getType() == Cave::Entity::Type::Genom
					&& Cave::Entity::Genom::hasLook(under)) {
					using G = Cave::Entity::Genom;
					const int frame = G::frameFromBgTexture(under.getCurrentTextureIndex());
					int layers[G::LAYER_COUNT];
					G::layerTextures(under.spawnCredit, frame, layers);
					for (int i = 0; i < G::LAYER_COUNT; ++i) {
						if (layers[i] == Cave::Entity::NO_TEXTURE_INDEX) continue;
						pushCropped(m_trapMonsterDraws, cellX, cellY, layers[i], ep, tp,
							G::layerTint(under.spawnCredit, i));
					}
				}
				else if (under.getType() == Cave::Entity::Type::Fish) {
					const int monsterTex = under.getCurrentTextureIndex();
					const sf::Color tint = Cave::Entity::Fish::hasLook(under)
						? Cave::Entity::Fish::spriteTint(under.spawnCredit)
						: sf::Color::White;
					pushCropped(m_trapMonsterDraws, cellX, cellY, monsterTex, ep, tp, tint);
				}
				else {
					const int monsterTex = under.getCurrentTextureIndex();
					pushCropped(m_trapMonsterDraws, cellX, cellY, monsterTex, ep, tp);
				}
				if (cageTex != Cave::Entity::NO_TEXTURE_INDEX && isTrapCageFrame(cageTex))
					pushCropped(m_trapCageDraws, cellX, cellY, cageTex, ep, tp);
			};
			// Compressor suck already draws prey under the open mouth in TileRenderer —
			// never restamp coral/bud on top of that stack.
			using Comp = Cave::Entity::Compressor;
			const bool compressorSucking = cell.getType() == Cave::Entity::Type::Compressor
				&& cell.isIntoTransition()
				&& Comp::mode(cell) == Comp::MODE_SUCKING;
			const bool pusherCoralPrev = !compressorSucking
				&& (cell.isPushTransition() || cell.isIntoTransition())
				&& (isCoralFrame(prevTex) || isCoralBudFrame(prevTex));
			// Dig into shale: rotation was stashed at move time; floor previous so the
			// unrotated wedge never appears, and restamp a rotated dig ghost.
			const bool shaleDigPrev = !compressorSucking
				&& (cell.isIntoTransition() || cell.isPushTransition())
				&& index < static_cast<int>(m_shaleDigTex.size())
				&& m_shaleDigTex[static_cast<size_t>(index)] >= 0;
			if (index < static_cast<int>(m_shaleDigTex.size())
				&& m_shaleDigTex[static_cast<size_t>(index)] >= 0
				&& !cell.isIntoTransition() && !cell.isPushTransition()) {
				m_shaleDigTex[static_cast<size_t>(index)] = -1;
				m_shaleDigRot[static_cast<size_t>(index)] = 0;
			}
			if (cellIsCoral || coralAwayGhost || cellIsCoralBud || coralBudAwayGhost) {
				entities.push_back(Cave::Entity::Space());
			}
			else if (cellIsTrapCage) {
				entities.push_back(Cave::Entity::Space());
				const Cave::Entity::Base under =
					makeTrapContainedVisual(cell.spawnCredit, cell.extra, cell.direction);
				pushTrapCageStack(cell, under, false);
				// Surface strip above the cage (drawn after trap overlays).
				if (isElixirSurfaceUnder(index)) {
					m_elixirSurfaceDraws.push_back(WaterDraw{
						cellX, cellY, Cave::Entity::Elixir::syncedSurfaceFrame() });
				}
			}
			else if (trapCageAwayGhost) {
				entities.push_back(Cave::Entity::Space());
				int credit = 0;
				int look = 0;
				Cave::Entity::Direction face = Cave::Entity::Direction::NO_DIRECTION;
				const Cave::Entity::Direction dir = cell.getTransitionDirection();
				const int dest = getIndex(index, dir);
				if (inBounds(dest) && isTrapCageType(getEntityType(dest))
					&& caveEntities[static_cast<size_t>(dest)].isIntoTransition()
					&& caveEntities[static_cast<size_t>(dest)].getTransitionDirection() == dir) {
					credit = caveEntities[static_cast<size_t>(dest)].spawnCredit;
					look = caveEntities[static_cast<size_t>(dest)].extra;
					face = caveEntities[static_cast<size_t>(dest)].direction;
				}
				const Cave::Entity::Base under = makeTrapContainedVisual(credit, look, face);
				pushTrapCageStack(cell, under, true);
				if (isElixirSurfaceUnder(index)) {
					m_elixirSurfaceDraws.push_back(WaterDraw{
						cellX, cellY, Cave::Entity::Elixir::syncedSurfaceFrame() });
				}
			}
			else if ((cell.isIntoTransition() || cell.isPushTransition())
				&& isTrapCageFrame(prevTex)) {
				// Jim (or other occupant) collecting a full trap: cage is the into-previous
				// layer. Restamp monster+cage overlays and keep the occupant current.
				FullTrapPayload payload{};
				if (index >= 0 && static_cast<size_t>(index) < m_trapSlideUnder.size())
					payload = m_trapSlideUnder[static_cast<size_t>(index)];
				const Cave::Entity::Base under = makeTrapContainedVisual(
					payload.monsterType, payload.look, payload.facing);
				pushTrapCageStack(cell, under, true);
				Cave::Entity::Base visual = cell;
				const int disp = cell.getTransitionDisplacement();
				Cave::Entity::Animation floor = Cave::Entity::Space().getAnimation();
				visual.applyTransitionAmination(floor);
				visual.setTransitionDisplacement(disp);
				entities.push_back(std::move(visual));
				if (isElixirSurfaceUnder(index)) {
					m_elixirSurfaceDraws.push_back(WaterDraw{
						cellX, cellY, Cave::Entity::Elixir::syncedSurfaceFrame() });
				}
			}
			else if (pusherCoralPrev) {
				// Keep Jim/occupant, but drop opaque coral/bud previous from the tile
				// layer (black sprite bg would cover him). Leaving half rides the overlay.
				if (isCoralFrame(prevTex))
					pushCropped(m_coralDraws, cellX, cellY, prevTex,
						cell.getPreviousPosition(), cell.getPreviousTextureCoords());
				else
					pushCropped(m_coralBudFreeDraws, cellX, cellY, prevTex,
						cell.getPreviousPosition(), cell.getPreviousTextureCoords());
				Cave::Entity::Base visual = cell;
				const int disp = cell.getTransitionDisplacement();
				Cave::Entity::Animation floor = Cave::Entity::Space().getAnimation();
				visual.applyTransitionAmination(floor);
				visual.setTransitionDisplacement(disp);
				entities.push_back(std::move(visual));
			}
			else if (shaleDigPrev) {
				const int digTex = m_shaleDigTex[static_cast<size_t>(index)];
				const int digRot = m_shaleDigRot[static_cast<size_t>(index)];
				const sf::IntRect ep = cell.getPreviousPosition();
				WaterDraw ghost;
				ghost.x = cellX;
				ghost.y = cellY;
				ghost.frame = digTex;
				ghost.rot = digRot;
				ghost.ox = ep.position.x;
				ghost.oy = ep.position.y;
				ghost.ow = ep.size.x;
				ghost.oh = ep.size.y;
				// Full-frame source; draw bakes rotation then crops to the dig wedge.
				ghost.tox = 0;
				ghost.toy = 0;
				ghost.tow = 32;
				ghost.toh = 32;
				m_shaleDraws.push_back(ghost);
				Cave::Entity::Base visual = cell;
				const int disp = cell.getTransitionDisplacement();
				Cave::Entity::Animation floor = Cave::Entity::Space().getAnimation();
				visual.applyTransitionAmination(floor);
				visual.setTransitionDisplacement(disp);
				entities.push_back(std::move(visual));
			}
			else if (cell.getType() == Cave::Entity::Type::Water || cellAboveWaterStamp) {
				Cave::Entity::Base visual = Cave::Entity::Space();
				if (cell.isAwayTransition() && !coralBudAwayGhost) {
					auto prev = cell.copyAwayAnimation(cell.getTransitionDirection());
					if (prev) {
						Cave::Entity::Animation anim = *prev;
						visual.applyAwayTransition(cell.getTransitionDirection(), anim);
						visual.setTransitionDisplacement(cell.getTransitionDisplacement());
					}
					// Carry Genom/Fish look onto the Space stand-in so tinted/layered
					// away ghosts keep their colour under the water overlay.
					if ((cell.spawnCredit & Cave::Entity::Genom::LOOK_VALID) != 0)
						visual.spawnCredit = cell.spawnCredit;
					else if (cell.homeIndex != -1
						&& (cell.homeIndex & Cave::Entity::Genom::LOOK_VALID) != 0)
						visual.spawnCredit = cell.homeIndex;
				}
				// Restored open-gate away ghosts stash look in homeIndex — Space
				// stand-ins read Genom/Fish look from spawnCredit.
				if (cellIsGate && cell.homeIndex != -1
					&& (cell.homeIndex & Cave::Entity::Genom::LOOK_VALID) != 0)
					visual.spawnCredit = cell.homeIndex;
				entities.push_back(std::move(visual));
			}
			else if (cell.getType() == Cave::Entity::Type::Shale) {
				// Rotated ground overlay — Space underlay so the unrotated tile is hidden.
				const int tex = cell.getCurrentTextureIndex();
				if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
					WaterDraw body{ cellX, cellY, tex };
					body.rot = Cave::Entity::Shale::rotationDegrees(cell);
					m_shaleDraws.push_back(body);
				}
				entities.push_back(Cave::Entity::Space());
			}
			else if (Cave::Entity::Quasar::isAttacking(cell)) {
				// Rotated body overlay — Space underlay so the unrotated tile is hidden.
				const int tex = cell.getCurrentTextureIndex();
				if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
					WaterDraw body{ cellX, cellY, tex };
					body.rot = Cave::Entity::Quasar::facingDegrees(getEntityDirection(index));
					m_quasarBodyDraws.push_back(body);
				}
				entities.push_back(Cave::Entity::Space());
			}
			else if (cell.getType() == Cave::Entity::Type::Elixir) {
				// Surface / leave-slide: Space underlay like water so elixir frames never
				// become slide wedges, and the leaving occupant ghost stays visible.
				// Body: opaque tile-layer frame (no transitions on solid body).
				if (cell.isAwayTransition() || isElixirSurface(index)) {
					Cave::Entity::Base visual = Cave::Entity::Space();
					if (cell.isAwayTransition()) {
						auto prev = cell.copyAwayAnimation(cell.getTransitionDirection());
						if (prev) {
							Cave::Entity::Animation anim = *prev;
							visual.applyAwayTransition(cell.getTransitionDirection(), anim);
							visual.setTransitionDisplacement(cell.getTransitionDisplacement());
						}
						if ((cell.spawnCredit & Cave::Entity::Genom::LOOK_VALID) != 0)
							visual.spawnCredit = cell.spawnCredit;
						else if (cell.homeIndex != -1
							&& (cell.homeIndex & Cave::Entity::Genom::LOOK_VALID) != 0)
							visual.spawnCredit = cell.homeIndex;
					}
					entities.push_back(std::move(visual));
					m_elixirSurfaceDraws.push_back(WaterDraw{
						cellX, cellY, Cave::Entity::Elixir::syncedSurfaceFrame() });
				}
				else {
					Cave::Entity::Base visual = cell;
					visual.setAnimation(Cave::Entity::Animation{
						{ Cave::Entity::Elixir::BODY_FRAME }, 0 });
					entities.push_back(std::move(visual));
				}
			}
			else if (Cave::Entity::Soul::isForming(cell)
				|| Cave::Entity::Soul::isOnBirthCell(cell, index)) {
				// Birth cell (forming or stuck formed): solid body underlay + soul
				// overlay + surface strip on top so the continuum never gaps.
				Cave::Entity::Base body = Cave::Entity::Elixir();
				body.setAnimation(Cave::Entity::Animation{
					{ Cave::Entity::Elixir::BODY_FRAME }, 0 });
				entities.push_back(std::move(body));
				const int tex = cell.getCurrentTextureIndex();
				if (tex != Cave::Entity::NO_TEXTURE_INDEX)
					m_soulFormDraws.push_back(WaterDraw{ cellX, cellY, tex });
				m_elixirSurfaceDraws.push_back(WaterDraw{
					cellX, cellY, Cave::Entity::Elixir::syncedSurfaceFrame() });
			}
			else if (isElixirSurfaceUnder(index)) {
				// Occupant sitting in the strip: entity in the tile layer (normal slide),
				// surface strip restamped above after tiles (never as a slide wedge).
				// Funnel soul-absorb must keep the Soul previous so TileRenderer can stack
				// soul under funnel under the surface strip (Space-floor strip would drop it).
				const bool funnelSoulAbsorb = cell.getType() == Cave::Entity::Type::Funnel
					&& cell.isIntoTransition()
					&& Cave::Entity::Funnel::mode(cell) == Cave::Entity::Funnel::MODE_ABSORB
					&& Cave::Entity::Soul::isSoulTexture(prevTex);
				if (funnelSoulAbsorb) {
					entities.push_back(cell);
				}
				else if (cell.isIntoTransition() || cell.isPushTransition()) {
					Cave::Entity::Base visual = cell;
					const int disp = cell.getTransitionDisplacement();
					Cave::Entity::Animation floor = Cave::Entity::Space().getAnimation();
					visual.applyTransitionAmination(floor);
					visual.setTransitionDisplacement(disp);
					entities.push_back(std::move(visual));
				}
				else
					entities.push_back(cell);
				m_elixirSurfaceDraws.push_back(WaterDraw{
					cellX, cellY, Cave::Entity::Elixir::syncedSurfaceFrame() });
			}
			else
				entities.push_back(cell);
			if (index < static_cast<int>(m_coveredGate.size())
				&& m_coveredGate[static_cast<size_t>(index)].getType() == Cave::Entity::Type::Flipflop) {
				const int tex = m_coveredGate[static_cast<size_t>(index)].getCurrentTextureIndex();
				if (tex != Cave::Entity::NO_TEXTURE_INDEX)
					m_flipflopDraws.push_back(WaterDraw{ cellX, cellY, tex });
			}
			if (wet) {
				m_waterDraws.push_back(WaterDraw{
					static_cast<float>(x * 32),
					static_cast<float>(y * 32),
					waterDrawFrame(index)
				});
			}
			if (cell.getType() == Cave::Entity::Type::Lava) {
				m_lavaDraws.push_back(WaterDraw{
					static_cast<float>(x * 32),
					static_cast<float>(y * 32),
					0
				});
			}
			// Nebula / elixir wave masks: full tile, or dig into-wedge matching underlay.
			{
				using N = Cave::Entity::Nebula;
				using R = Cave::Entity::NebulaRegen;
				using E = Cave::Entity::Elixir;
				auto pushMask = [](std::vector<WaterDraw>& out, float cx, float cy, const sf::IntRect& ep) {
					if (ep.size.x <= 0 || ep.size.y <= 0) return;
					WaterDraw d;
					d.x = cx;
					d.y = cy;
					d.frame = 0;
					d.ox = ep.position.x;
					d.oy = ep.position.y;
					d.ow = ep.size.x;
					d.oh = ep.size.y;
					out.push_back(d);
				};
				const auto isNebulaTex = [](int tex) {
					return (tex >= N::FRAME_BASE && tex < N::FRAME_BASE + N::FRAME_COUNT)
						|| (tex >= R::FRAME_BASE && tex < R::FRAME_BASE + R::FRAME_COUNT);
				};
				const auto isElixirTex = [](int tex) {
					return E::isElixirTexture(tex);
				};
				if (cell.getType() == Cave::Entity::Type::Nebula
					|| cell.getType() == Cave::Entity::Type::NebulaRegen) {
					pushMask(m_nebulaDraws, cellX, cellY, { { 0, 0 }, { 32, 32 } });
				}
				else if (cell.isIntoTransition()
					&& isNebulaTex(cell.getPreviousTextureIndex())) {
					pushMask(m_nebulaDraws, cellX, cellY, cell.getPreviousPosition());
				}
				// Body / strip-under occupants get the color wave; exposed surface
				// strips restamp after post-FX and stay out of this mask.
				if ((cell.getType() == Cave::Entity::Type::Elixir
						&& !isElixirSurface(index))
					|| isElixirSurfaceUnder(index)) {
					pushMask(m_elixirDraws, cellX, cellY, { { 0, 0 }, { 32, 32 } });
				}
				else if (cell.isIntoTransition()
					&& isElixirTex(cell.getPreviousTextureIndex())) {
					pushMask(m_elixirDraws, cellX, cellY, cell.getPreviousPosition());
				}
				// Crazed Funnel: elixir color waves over the body (frame=1 → intense G mask).
				// Never while waterlogged, morphing back, or while the slide overlaps water.
				if (cell.getType() == Cave::Entity::Type::FunnelCrazed
					&& Cave::Entity::FunnelCrazed::mode(cell)
						!= Cave::Entity::FunnelCrazed::MODE_BECOME_NORMAL) {
					bool crazedUnderwater = wet;
					if (!crazedUnderwater && cell.isTransitioning()) {
						const Cave::Entity::Direction td = cell.getTransitionDirection();
						const int from = getIndex(index, Cave::Entity::oppositeDirection(td));
						if (inBounds(from) && isWaterCell(from))
							crazedUnderwater = true;
						const int toward = getIndex(index, td);
						if (inBounds(toward) && isWaterCell(toward))
							crazedUnderwater = true;
					}
					if (!crazedUnderwater) {
						auto pushCrazed = [&](float cx, float cy) {
							WaterDraw d;
							d.x = cx;
							d.y = cy;
							d.frame = 1; // drawElixirMask writes G for extreme sat
							d.ox = 0;
							d.oy = 0;
							d.ow = 32;
							d.oh = 32;
							m_elixirDraws.push_back(d);
						};
						if (cell.isTransitioning()) {
							const auto pos = slidePos(x, y, cell);
							pushCrazed(pos.first, pos.second);
						}
						else {
							pushCrazed(cellX, cellY);
						}
					}
				}
				// Paragon / forming SoulBullet→Paragon burst / Zohal-laid boulder:
				// hyper-neon elixir waves on land only (frame=2 → R+B mask).
				// Wet Paragon uses a subtler center-tile wave instead.
				if (!wet
					&& (cell.getType() == Cave::Entity::Type::Paragon
						|| cell.getType() == Cave::Entity::Type::SoulBulletExplosion
						|| Cave::Entity::Boulder::isZohalMarked(cell))) {
					auto pushParagon = [&](float cx, float cy) {
						WaterDraw d;
						d.x = cx;
						d.y = cy;
						d.frame = 2;
						d.ox = 0;
						d.oy = 0;
						d.ow = 32;
						d.oh = 32;
						m_elixirDraws.push_back(d);
					};
					if (cell.isTransitioning()) {
						const auto pos = slidePos(x, y, cell);
						pushParagon(pos.first, pos.second);
					}
					else {
						pushParagon(cellX, cellY);
					}
				}
				// Soul (forming + idle): same color-wave mask, glued to the slide
				// position. Skip while waterlogged, under TrapOpen / open gate, emerging
				// from a Well, or compressor prey — hosts stay un-waved above the Soul.
				if (cell.getType() == Cave::Entity::Type::Soul && !wet) {
					const bool underTrapOpen = index < static_cast<int>(m_cosmicOver.size())
						&& m_cosmicOver[static_cast<size_t>(index)].getType()
							== Cave::Entity::Type::TrapOpen;
					const bool underGate = index < static_cast<int>(m_coveredGate.size())
						&& (m_coveredGate[static_cast<size_t>(index)].getType()
								== Cave::Entity::Type::Gate
							|| m_coveredGate[static_cast<size_t>(index)].getType()
								== Cave::Entity::Type::PrivateGate);
					bool wellEmerging = false;
					if (cell.isIntoTransition()) {
						const Cave::Entity::Direction td = cell.getTransitionDirection();
						const int from = getIndex(index, Cave::Entity::oppositeDirection(td));
						if (inBounds(from)
							&& getEntityType(from) == Cave::Entity::Type::Well
							&& caveEntities[static_cast<size_t>(from)].isAwayTransition()
							&& caveEntities[static_cast<size_t>(from)].getTransitionDirection()
								== td)
							wellEmerging = true;
					}
					const int below = getIndex(index, Cave::Entity::Direction::DOWN);
					bool compressorPrey = false;
					if (inBounds(below)
						&& getEntityType(below) == Cave::Entity::Type::Compressor) {
						using CompHold = Cave::Entity::Compressor;
						const int mode = CompHold::mode(caveEntities[static_cast<size_t>(below)]);
						compressorPrey = (mode == CompHold::MODE_OPENING
								|| mode == CompHold::MODE_SUCKING)
							&& caveEntities[static_cast<size_t>(below)].targetIndex == index;
					}
					if (!underTrapOpen && !underGate && !wellEmerging && !compressorPrey) {
						if (cell.isTransitioning()) {
							const auto pos = slidePos(x, y, cell);
							pushMask(m_elixirDraws, pos.first, pos.second, { { 0, 0 }, { 32, 32 } });
						}
						else {
							pushMask(m_elixirDraws, cellX, cellY, { { 0, 0 }, { 32, 32 } });
						}
					}
				}
			}
			if (cellIsCoral && coralBudUnder) {
				const Cave::Entity::Base& bud = m_cosmicOver[static_cast<size_t>(index)];
				const int budTex = bud.getCurrentTextureIndex();
				pushFull(m_coralBudDraws, cellX, cellY, budTex);
			}
			if (cellIsCoral) {
				const int tex = cell.getCurrentTextureIndex();
				if (cell.isTransitioning())
					pushCropped(m_coralDraws, cellX, cellY, tex,
						cell.getCurrentPosition(), cell.getCurrentTextureCoords());
				else
					pushFull(m_coralDraws, cellX, cellY, tex);
			}
			else if (coralAwayGhost) {
				// Cropped to this cell only — safe while a compressor below sucks the
				// into-half under its mouth (TileRenderer). Skipping this made coral vanish.
				pushCropped(m_coralDraws, cellX, cellY, cell.getPreviousTextureIndex(),
					cell.getPreviousPosition(), cell.getPreviousTextureCoords());
			}
			if (cellIsCoralBud) {
				const int tex = cell.getCurrentTextureIndex();
				if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
					if (cell.isTransitioning()) {
						const auto pos = slidePos(x, y, cell);
						pushFull(m_coralBudFreeDraws, pos.first, pos.second, tex);
					}
					else {
						pushFull(m_coralBudFreeDraws, cellX, cellY, tex);
					}
				}
			}
			else if (coralBudAwayGhost) {
				// Normal rise: dest CoralBud full-slide covers both cells.
				// Compressor suck: dest is the mouth — restamp the seat away-half here.
				const int below = getIndex(index, Cave::Entity::Direction::DOWN);
				const bool suckedByCompressor = inBounds(below)
					&& getEntityType(below) == Cave::Entity::Type::Compressor
					&& caveEntities[below].isIntoTransition()
					&& Comp::mode(caveEntities[below]) == Comp::MODE_SUCKING;
				if (suckedByCompressor)
					pushCropped(m_coralBudFreeDraws, cellX, cellY, cell.getPreviousTextureIndex(),
						cell.getPreviousPosition(), cell.getPreviousTextureCoords());
			}
			// Restamp gate / lock above Space/water, or above an occupant covering an open gate.
			if (cellAboveWaterStamp) {
				const int tex = cell.getCurrentTextureIndex();
				if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
					m_gateDraws.push_back(WaterDraw{
						static_cast<float>(x * 32),
						static_cast<float>(y * 32),
						tex
					});
				}
			}
			else if (index < static_cast<int>(m_coveredGate.size())) {
				const Cave::Entity::Base& covered = m_coveredGate[static_cast<size_t>(index)];
				const Cave::Entity::Type ct = covered.getType();
				if (ct == Cave::Entity::Type::Gate || ct == Cave::Entity::Type::PrivateGate
					|| ct == Cave::Entity::Type::Lock) {
					const int tex = covered.getCurrentTextureIndex();
					if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
						m_gateDraws.push_back(WaterDraw{
							static_cast<float>(x * 32),
							static_cast<float>(y * 32),
							tex
						});
					}
				}
			}
			// Break crack while digging gravel, and keep it through the dig-into slide
			// (Jim's into-transition previous underlay is still the gravel frame).
			{
				using G = Cave::Entity::Gravel;
				auto pushGravelBreak = [&](int overlayFrame, const sf::IntRect& ep) {
					if (overlayFrame < 0 || overlayFrame >= G::OVERLAY_FRAMES) return;
					if (ep.size.x <= 0 || ep.size.y <= 0) return;
					WaterDraw d;
					d.x = cellX;
					d.y = cellY;
					d.frame = overlayFrame;
					d.ox = ep.position.x;
					d.oy = ep.position.y;
					d.ow = ep.size.x;
					d.oh = ep.size.y;
					d.tox = ep.position.x;
					d.toy = ep.position.y;
					d.tow = ep.size.x;
					d.toh = ep.size.y;
					m_gravelBreakDraws.push_back(d);
				};
				if (cell.getType() == Cave::Entity::Type::Gravel && cell.extra > 0) {
					pushGravelBreak(G::overlayFrame(cell.extra), { { 0, 0 }, { 32, 32 } });
				}
				else if (cell.isIntoTransition()) {
					const int prev = cell.getPreviousTextureIndex();
					if (prev >= G::FRAME_BASE && prev < G::FRAME_BASE + G::FRAME_COUNT)
						pushGravelBreak(G::overlayFrame(G::DIG_TICKS), cell.getPreviousPosition());
				}
			}
		}
	}
	// Beam overlays for EVERY active Quasar (not just ones in the camera tile loop).
	// Off-screen Quasars still kill along their LOS — their on-screen segments must draw.
	{
		std::vector<int> beamCells;
		beamCells.reserve(64);
		for (int qi = 0; qi < width * height; ++qi) {
			const Cave::Entity::Base& qent = caveEntities[static_cast<size_t>(qi)];
			if (!Cave::Entity::Quasar::isBeamActive(qent)) continue;
			const int beamTex = quasarBeamFrame(qent);
			if (beamTex == Cave::Entity::NO_TEXTURE_INDEX) continue;
			const Cave::Entity::Direction shoot = getEntityDirection(qi);
			const int rot = Cave::Entity::Quasar::facingDegrees(shoot);
			collectQuasarBeamCells(qi, shoot, beamCells);
			if (beamCells.empty()) continue;

			bool anyVisible = false;
			for (int bc : beamCells) {
				const int bx = bc % width;
				const int by = bc / width;
				if (bx < min_x || bx >= max_x || by < min_y || by >= max_y)
					continue;
				anyVisible = true;
				WaterDraw beam{
					static_cast<float>(bx * 32),
					static_cast<float>(by * 32),
					beamTex
				};
				beam.rot = rot;
				m_quasarBeamDraws.push_back(beam);
			}
			if (!anyVisible) continue;

			const int first = beamCells.front();
			const int last = beamCells.back();
			QuasarBeamWave wave;
			wave.origin = {
				static_cast<float>((first % width) * 32 + 16),
				static_cast<float>((first / width) * 32 + 16)
			};
			const sf::Vector2f tip{
				static_cast<float>((last % width) * 32 + 16),
				static_cast<float>((last / width) * 32 + 16)
			};
			wave.dir = tip - wave.origin;
			wave.length = std::sqrt(
				wave.dir.x * wave.dir.x + wave.dir.y * wave.dir.y);
			if (wave.length < 1.f) {
				switch (shoot) {
				case Cave::Entity::Direction::LEFT:  wave.dir = { -1.f, 0.f }; break;
				case Cave::Entity::Direction::RIGHT: wave.dir = { 1.f, 0.f }; break;
				case Cave::Entity::Direction::UP:    wave.dir = { 0.f, -1.f }; break;
				case Cave::Entity::Direction::DOWN:  wave.dir = { 0.f, 1.f }; break;
				default: break;
				}
				wave.length = 32.f;
			}
			else {
				wave.dir.x /= wave.length;
				wave.dir.y /= wave.length;
				wave.length += 16.f;
			}
			m_quasarBeamWaves.push_back(wave);
		}
	}
	// While any Jim / Jimlin is parasite-infested, full-slide them into empty so the
	// Space into-wedge cannot show through the transparent overlay as a black square.
	bool jimParasiteFullSlide = m_jimParasiteOverlayFrame >= 0;
	if (!jimParasiteFullSlide) {
		for (int p = 0; p < Net::MaxPlayers; ++p) {
			if (m_playerParasite[static_cast<size_t>(p)] > 0) {
				jimParasiteFullSlide = true;
				break;
			}
		}
	}
	if (!jimParasiteFullSlide) {
		for (int frames : m_jimlinParasiteFrames) {
			if (frames > 0) {
				jimParasiteFullSlide = true;
				break;
			}
		}
	}
	m_tileRenderer.updateTexture(entities, { 0, 0 },
		sf::IntRect({ min_x, min_y }, { max_x - min_x, max_y - min_y }), 0, jimTint, true,
		jimParasiteFullSlide,
		m_editorPreview && !m_editorSimulate);

	std::vector<Cave::Entity::Base> cosmics;
	ensureCosmicUnder();
	for (int y = min_y; y < max_y; ++y) {
		for (int x = min_x; x < max_x; ++x) {
			const int index = y * width + x;
			if (index < static_cast<int>(m_cosmicOver.size())) {
				Cave::Entity::Base over = m_cosmicOver[static_cast<size_t>(index)];
				const Cave::Entity::Base& cell = caveEntities[static_cast<size_t>(index)];
				// Lock hunter bubbles to the prey's slide so they stay glued.
				if (over.getType() == Cave::Entity::Type::HiveHunterBubble
					&& cell.isTransitioning()) {
					Cave::Entity::Animation spaceAnim = Cave::Entity::Space().getAnimation();
					const Cave::Entity::Direction dir = cell.getTransitionDirection();
					const int disp = cell.getTransitionDisplacement();
					if (cell.isIntoTransition())
						over.applyIntoTransition(dir, spaceAnim);
					else if (cell.isAwayTransition())
						over.applyAwayTransition(dir, spaceAnim);
					else if (cell.isPushTransition())
						over.applyPushTransition(dir, spaceAnim);
					over.setTransitionDisplacement(disp);
				}
				// Parasite on Jim: glue to his slide with NO Space previous — Space as
				// previous paints a black tile over the player while he moves.
				else if (over.getType() == Cave::Entity::Type::Parasite
					&& cell.isTransitioning()
					&& Cave::Entity::isHuntTarget(cell.getType())) {
					Cave::Entity::Animation noPrev;
					noPrev.frames.push_back(Cave::Entity::NO_TEXTURE_INDEX);
					const Cave::Entity::Direction dir = cell.getTransitionDirection();
					const int disp = cell.getTransitionDisplacement();
					if (cell.isIntoTransition())
						over.applyIntoTransition(dir, noPrev);
					else if (cell.isAwayTransition())
						over.applyAwayTransition(dir, noPrev);
					else if (cell.isPushTransition())
						over.applyPushTransition(dir, noPrev);
					over.setTransitionDisplacement(disp);
				}
				// Leaving half of a fall/push still draws the prey on this cell while
				// the live bubble sits on the dest — stamp a matching bubble ghost.
				// Skip collector deposit spit: TileRenderer keeps the shell under his body.
				else if (over.getType() == Cave::Entity::Type::NoType
					&& (cell.isAwayTransition() || cell.isPushTransition())
					&& !Cave::Entity::isHiveHauler(getEntityType(index))) {
					const Cave::Entity::Direction dir = cell.getTransitionDirection();
					const int dest = getIndex(index, dir);
					if (inBounds(dest)
						&& dest < static_cast<int>(m_cosmicOver.size())
						&& m_cosmicOver[static_cast<size_t>(dest)].getType()
							== Cave::Entity::Type::HiveHunterBubble
						&& caveEntities[static_cast<size_t>(dest)].isIntoTransition()
						&& caveEntities[static_cast<size_t>(dest)].getTransitionDirection() == dir) {
						Cave::Entity::Animation bubbleAnim =
							m_cosmicOver[static_cast<size_t>(dest)].getAnimation();
						// Empty current layer; previous layer is the bubble crop that
						// rides with the prey half still on this cell.
						if (cell.isAwayTransition())
							over.applyAwayTransition(dir, bubbleAnim);
						else
							over.applyPushTransition(dir, bubbleAnim);
						over.setTransitionDisplacement(cell.getTransitionDisplacement());
					}
				}
				// Collector still covering a downward spit — hide cosmic shell so it does not
				// paint over him; TileRenderer draws it under his body until the slide ends.
				bool haulerSpitCover = false;
				if (over.getType() == Cave::Entity::Type::HiveHunterBubble
					&& cell.isIntoTransition()
					&& cell.getTransitionDirection() == Cave::Entity::Direction::DOWN) {
					const int above = getIndex(index, Cave::Entity::Direction::UP);
					if (inBounds(above)
						&& Cave::Entity::isHiveHauler(getEntityType(above))
						&& caveEntities[static_cast<size_t>(above)].isAwayTransition()
						&& caveEntities[static_cast<size_t>(above)].getTransitionDirection()
							== Cave::Entity::Direction::DOWN)
						haulerSpitCover = true;
				}
				// CoralBud under Coral is drawn in the tile layer + coral restamp.
				const bool coralBudUnderCoral = over.getType() == Cave::Entity::Type::CoralBud
					&& cell.getType() == Cave::Entity::Type::Coral;
				// TrapOpen restamps with cages (under surface elixir), not in cosmic.
				if (over.getType() == Cave::Entity::Type::TrapOpen) {
					const int tex = over.getCurrentTextureIndex();
					if (tex != Cave::Entity::NO_TEXTURE_INDEX) {
						m_trapOpenDraws.push_back(WaterDraw{
							static_cast<float>(x * 32),
							static_cast<float>(y * 32),
							tex });
					}
					cosmics.push_back(Cave::Entity::Base());
				}
				else if (haulerSpitCover || coralBudUnderCoral)
					cosmics.push_back(Cave::Entity::Base());
				else if (Cave::Entity::Cosmic::isWanderer(over.getType())
					|| over.isTransitioning()
					|| over.getType() == Cave::Entity::Type::MimicTurn
					|| over.getType() == Cave::Entity::Type::HiveHunterBubble
					|| over.getType() == Cave::Entity::Type::Parasite
					|| over.getType() == Cave::Entity::Type::Viro)
					cosmics.push_back(std::move(over));
				else
					cosmics.push_back(Cave::Entity::Base());
			}
			else
				cosmics.push_back(Cave::Entity::Base());
		}
	}
	// No Space underlay — transparent cosmic parasites must show Jim underneath.
	m_cosmicRenderer.updateTexture(cosmics, { 0, 0 },
		sf::IntRect({ min_x, min_y }, { max_x - min_x, max_y - min_y }), 0, sf::Color::White, false);

	m_showInvincibleText = false;
	m_showPyrobeText = false;
	m_showLapisText = false;
	if (m_jimIndex == OUT_OF_BOUNDS_INDEX
		|| m_state == Cave::State::Load || m_state == Cave::State::End) {
		m_jimMagmaFireDrawFrame = -1;
		m_jimFreezeDrawFrame = -1;
		if (m_state == Cave::State::Load || m_state == Cave::State::End)
			m_breathDraws.clear();
	}
	const bool jimOrShip = m_jimIndex != OUT_OF_BOUNDS_INDEX
		&& (getEntityType(m_jimIndex) == Cave::Entity::Type::Jim
			|| Cave::Entity::isJimlinShip(getEntityType(m_jimIndex))
			|| Cave::Entity::isJimlinShipVariant(getEntityType(m_jimIndex)));
	if (jimOrShip && m_state != Cave::State::Load && m_state != Cave::State::End) {
		// World-space top-left of Jim's full sprite (not the clipped into-wedge rect,
		// which crawled across the tile during slides and dragged the buff text).
		const int jx = m_jimIndex % width;
		const int jy = m_jimIndex / width;
		int jimPx = jx * 32;
		int jimPy = jy * 32;
		const auto& jimEnt = caveEntities[m_jimIndex];
		if (jimEnt.isTransitioning()) {
			const int disp = jimEnt.getTransitionDisplacement();
			switch (jimEnt.getTransitionDirection()) {
			case Cave::Entity::Direction::RIGHT: jimPx = jx * 32 + disp - 32; break;
			case Cave::Entity::Direction::LEFT:  jimPx = jx * 32 + 32 - disp; break;
			case Cave::Entity::Direction::DOWN:  jimPy = jy * 32 + disp - 32; break;
			case Cave::Entity::Direction::UP:    jimPy = jy * 32 + 32 - disp; break;
			default: break;
			}
		}
		m_jimMagmaFireDrawPos = {
			static_cast<float>(jimPx),
			static_cast<float>(jimPy)
		};
		m_jimFreezeDrawPos = m_jimMagmaFireDrawPos;

		int buffStack = 0;
		auto placeBuffSeconds = [&](Renderer::TextRenderer& text, bool& showFlag,
			int frames, const sf::Color& color) {
			const int seconds = (frames + 63) / 64;
			if (seconds <= 0) return;
			const std::string label = std::to_string(seconds);
			const int textW = static_cast<int>(label.size()) * 16;
			const int px = jimPx + 16 - textW / 2;
			const int py = jimPy - 30 - buffStack * 18;
			buffStack++;
			text.updateText(px, py, label);
			text.setColor(color);
			showFlag = true;
		};
		if (isJimInvincible())
			placeBuffSeconds(m_invincibleText, m_showInvincibleText,
				m_jimInvincibleFrames, sf::Color::White);
		if (isJimPyrobe())
			placeBuffSeconds(m_pyrobeText, m_showPyrobeText,
				m_jimPyrobeFrames, sf::Color(255, 160, 40));
		if (isJimLapisBreath())
			placeBuffSeconds(m_lapisText, m_showLapisText,
				m_jimLapisFrames, sf::Color(80, 180, 255));
	}

	m_showPlayerName.assign(static_cast<size_t>(Net::MaxPlayers), false);
	if (m_game->isMultiplayer() && m_state != Cave::State::Load && m_state != Cave::State::End) {
		for (int i = 0; i < width * height; ++i) {
			if (getEntityType(i) != Cave::Entity::Type::Jim) continue;
			const int pid = caveEntities[i].spawnCredit;
			if (pid < 0 || pid >= Net::MaxPlayers) continue;
			const std::string& name = m_game->mpName(pid);
			if (name.empty()) continue;
			const sf::IntRect ep = caveEntities[i].getCurrentPosition();
			const int jx = i % width;
			const int jy = i / width;
			const int textW = static_cast<int>(name.size()) * 16;
			const int px = jx * 32 + ep.position.x + 16 - textW / 2;
			const int py = jy * 32 + ep.position.y + 32;
			m_playerNameText[static_cast<size_t>(pid)].updateText(px, py, name);
			m_playerNameText[static_cast<size_t>(pid)].setColor(sf::Color(255, 220, 80));
			m_showPlayerName[static_cast<size_t>(pid)] = true;
		}
	}
}

void Cave::Map::drawWaterMask(sf::RenderTarget& target) const {
	if (m_waterDraws.empty()) return;
	sf::RectangleShape cell({ 32.f, 32.f });
	using W = Cave::Entity::Water;
	auto hasGateOverlay = [&](float wx, float wy) {
		for (const WaterDraw& g : m_gateDraws) {
			if (g.x == wx && g.y == wy)
				return true;
		}
		return false;
	};
	for (const WaterDraw& w : m_waterDraws) {
		// Water-logged gates / locks stay out of both distort and Color-wave masks.
		if (hasGateOverlay(w.x, w.y))
			continue;
		const bool surface = w.frame >= W::SURFACE_BASE
			&& w.frame < W::SURFACE_BASE + W::SURFACE_COUNT;
		// R = body UV distort, G = Color brightness wave (body + surface).
		// Keep B=0 so lava's mask channel is not set on water tiles.
		if (!surface) {
			cell.setSize({ 32.f, 32.f });
			cell.setFillColor(sf::Color(255, 255, 0));
			cell.setPosition({ w.x, w.y });
			target.draw(cell);
			continue;
		}
		// Surface: full distort+Color on the lower half. Color (G) fades from
		// mid-tile to the top; UV distort (R) hits zero at 10px from the top.
		cell.setSize({ 32.f, 16.f });
		cell.setFillColor(sf::Color(255, 255, 0));
		cell.setPosition({ w.x, w.y + 16.f });
		target.draw(cell);
		const float midY = w.y + 16.f;
		const float zeroDistortY = w.y + 10.f;
		// G continues its mid→top fade; at y+10 that is 10/16 of full.
		const std::uint8_t gAtZeroR = static_cast<std::uint8_t>(255.f * 10.f / 16.f + 0.5f);
		const sf::Color atTop(0, 0, 0);
		const sf::Color atZeroR(0, gAtZeroR, 0);
		const sf::Color atMid(255, 255, 0);
		sf::Vertex fade[12] = {
			// y+10 → mid: R 0→full, G continues rising to full
			{ { w.x, zeroDistortY }, atZeroR },
			{ { w.x + 32.f, zeroDistortY }, atZeroR },
			{ { w.x + 32.f, midY }, atMid },
			{ { w.x, zeroDistortY }, atZeroR },
			{ { w.x + 32.f, midY }, atMid },
			{ { w.x, midY }, atMid },
			// top → y+10: R stays 0, G fades out to the top edge
			{ { w.x, w.y }, atTop },
			{ { w.x + 32.f, w.y }, atTop },
			{ { w.x + 32.f, zeroDistortY }, atZeroR },
			{ { w.x, w.y }, atTop },
			{ { w.x + 32.f, zeroDistortY }, atZeroR },
			{ { w.x, zeroDistortY }, atZeroR },
		};
		target.draw(fade, 12, sf::PrimitiveType::Triangles);
	}
}

void Cave::Map::drawLavaMask(sf::RenderTarget& target) const {
	if (m_lavaDraws.empty()) return;
	sf::RectangleShape cell({ 32.f, 32.f });
	// B = lava UV distort (shorter wavelengths; no Color caustic layer).
	cell.setFillColor(sf::Color(0, 0, 255));
	for (const WaterDraw& lava : m_lavaDraws) {
		cell.setPosition({ lava.x, lava.y });
		target.draw(cell);
	}
}

void Cave::Map::drawNebulaMask(sf::RenderTarget& target) const {
	if (m_nebulaDraws.empty()) return;
	sf::RectangleShape cell;
	// R = nebula color-wave mask (continuous Y/M/C interference in nebula_wave.frag).
	// Cropped rects match dig into-wedges so the wave shrinks with the tile.
	cell.setFillColor(sf::Color(255, 0, 0));
	for (const WaterDraw& n : m_nebulaDraws) {
		const float w = static_cast<float>(std::max(0, n.ow));
		const float h = static_cast<float>(std::max(0, n.oh));
		if (w <= 0.f || h <= 0.f) continue;
		cell.setSize({ w, h });
		cell.setPosition({ n.x + static_cast<float>(n.ox), n.y + static_cast<float>(n.oy) });
		target.draw(cell);
	}
}

void Cave::Map::drawElixirMask(sf::RenderTarget& target) const {
	if (m_elixirDraws.empty()) return;
	sf::RectangleShape cell;
	// R = soft elixir/soul; R+G = crazed Funnel; R+B = Paragon hyper-neon.
	for (const WaterDraw& e : m_elixirDraws) {
		const float w = static_cast<float>(std::max(0, e.ow));
		const float h = static_cast<float>(std::max(0, e.oh));
		if (w <= 0.f || h <= 0.f) continue;
		if (e.frame >= 2)
			cell.setFillColor(sf::Color(255, 0, 255));
		else if (e.frame != 0)
			cell.setFillColor(sf::Color(255, 255, 0));
		else
			cell.setFillColor(sf::Color(255, 0, 0));
		cell.setSize({ w, h });
		cell.setPosition({ e.x + static_cast<float>(e.ox), e.y + static_cast<float>(e.oy) });
		target.draw(cell);
	}
}

void Cave::Map::drawElixirSurfaceMask(sf::RenderTarget& target) const {
	if (m_elixirSurfaceDraws.empty()) return;
	sf::RectangleShape cell({ 32.f, 32.f });
	// Soft elixir R only — surface color-wave pass after distort FX.
	cell.setFillColor(sf::Color(255, 0, 0));
	for (const WaterDraw& e : m_elixirSurfaceDraws) {
		cell.setPosition({ e.x, e.y });
		target.draw(cell);
	}
}


void Cave::Map::drawWaterOverlays(sf::RenderTarget& target, sf::RenderStates states) const {
	if (m_waterDraws.empty()) return;
	try {
		const sf::Texture& tiles =
			m_game->imageManager.getTexture(Image::Texture::CaveTiles);
		const int cols = static_cast<int>(tiles.getSize().x) / 32;
		for (const WaterDraw& w : m_waterDraws) {
			if (w.frame < 0 || cols <= 0) continue;
			const int tx = w.frame % cols;
			const int ty = w.frame / cols;
			sf::Sprite water(tiles,
				sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
			water.setPosition({ w.x, w.y });
			target.draw(water, states);
		}
	}
	catch (...) {
	}
}

void Cave::Map::drawLoadingOverlays(sf::RenderTarget& target) const {
	if (m_state != Cave::State::Load && m_state != Cave::State::End) return;
	sf::RenderStates noShader;
	noShader.shader = nullptr;
	m_loadingTileRenderer.render(target, noShader);
}

void Cave::Map::drawElixirSurfaceOverlays(sf::RenderTarget& target, sf::RenderStates states) const {
	if (m_elixirSurfaceDraws.empty()) return;
	try {
		const sf::Texture& tiles =
			m_game->imageManager.getTexture(Image::Texture::CaveTiles);
		const int cols = static_cast<int>(tiles.getSize().x) / 32;
		for (const WaterDraw& e : m_elixirSurfaceDraws) {
			if (e.frame < 0 || cols <= 0) continue;
			const int tx = e.frame % cols;
			const int ty = e.frame / cols;
			sf::Sprite surface(tiles,
				sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
			surface.setPosition({ e.x, e.y });
			target.draw(surface, states);
		}
	}
	catch (...) {
	}
}

void Cave::Map::draw(sf::RenderTarget& target, sf::RenderStates states) const {
	if (!m_flipflopDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (const WaterDraw& d : m_flipflopDraws) {
				if (d.frame < 0 || cols <= 0) continue;
				const int tx = d.frame % cols;
				const int ty = d.frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setPosition({ d.x, d.y });
				target.draw(spr, states);
			}
		}
		catch (...) {
		}
	}
	m_tileRenderer.render(target, states);
	if (!m_singerDoorOver.empty() && m_game) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			const int cells = std::min(width * height, static_cast<int>(m_singerDoorOver.size()));
			for (int i = 0; i < cells; ++i) {
				const auto& door = m_singerDoorOver[static_cast<size_t>(i)];
				if (door.getType() != Cave::Entity::Type::SingerDoor) continue;
				const int frame = door.getCurrentTextureIndex();
				if (frame < 0 || cols <= 0) continue;
				const int tx = frame % cols;
				const int ty = frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setPosition({ static_cast<float>((i % width) * 32), static_cast<float>((i / width) * 32) });
				target.draw(spr, states);
			}
		}
		catch (...) {
		}
	}
	// Shale sits at ground level: Space underlay + rotated sprite right after tiles.
	// Dig wedges bake rotation into a 32x32 RT, then crop the undug region so the
	// tile keeps its orientation while being dug.
	if (!m_shaleDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			static sf::RenderTexture shaleRt;
			static bool shaleRtReady = false;
			if (!shaleRtReady) {
				if (shaleRt.resize({ 32u, 32u })) {
					shaleRt.setSmooth(false);
					shaleRtReady = true;
				}
			}
			if (!shaleRtReady) {
				// Fall through without shale overlays if RT alloc failed.
			}
			else for (const WaterDraw& d : m_shaleDraws) {
				if (d.frame < 0 || cols <= 0 || d.ow <= 0 || d.oh <= 0) continue;
				const int tx = d.frame % cols;
				const int ty = d.frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setOrigin({ 16.f, 16.f });
				spr.setPosition({ 16.f, 16.f });
				spr.setRotation(sf::degrees(static_cast<float>(d.rot)));
				spr.setColor(d.tint);
				shaleRt.clear(sf::Color::Transparent);
				shaleRt.draw(spr);
				shaleRt.display();
				sf::Sprite out(shaleRt.getTexture(),
					sf::IntRect(sf::Vector2i(d.ox, d.oy), sf::Vector2i(d.ow, d.oh)));
				out.setPosition({ d.x + static_cast<float>(d.ox),
					d.y + static_cast<float>(d.oy) });
				target.draw(out, states);
			}
		}
		catch (...) {
		}
	}
	// Forming Soul above solid body (surface strip comes after traps so empty/full
	// traps sitting in the strip stay under the continuum).
	if (!m_soulFormDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (const WaterDraw& s : m_soulFormDraws) {
				if (s.frame < 0 || cols <= 0) continue;
				const int tx = s.frame % cols;
				const int ty = s.frame / cols;
				sf::Sprite form(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				form.setPosition({ s.x, s.y });
				target.draw(form, states);
			}
		}
		catch (...) {
		}
	}
	// Coral / bud / trap cages + TrapOpen above Space, under freeze + surface elixir:
	//   Space → [under-bud | free/moving bud] → coral → trap monster → trap cage
	//     → TrapOpen → freeze / monster overdraws → elixir surface → cosmic → water
	// Free buds draw under coral so eject slides don't paint over the coral.
	if (!m_coralBudDraws.empty() || !m_coralDraws.empty() || !m_coralBudFreeDraws.empty()
		|| !m_trapMonsterDraws.empty() || !m_trapCageDraws.empty()
		|| !m_trapOpenDraws.empty()
		|| !m_quasarBodyDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			auto drawOverlay = [&](const WaterDraw& d) {
				if (d.frame < 0 || cols <= 0 || d.ow <= 0 || d.oh <= 0) return;
				const int tx = d.frame % cols;
				const int ty = d.frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(
						sf::Vector2i(tx * 32 + d.tox, ty * 32 + d.toy),
						sf::Vector2i(d.tow, d.toh)));
				// Always center+rotate so DOWN (0°) still applies a consistent transform.
				spr.setOrigin({ static_cast<float>(d.tow) * 0.5f,
					static_cast<float>(d.toh) * 0.5f });
				spr.setPosition({
					d.x + static_cast<float>(d.ox) + static_cast<float>(d.tow) * 0.5f,
					d.y + static_cast<float>(d.oy) + static_cast<float>(d.toh) * 0.5f
				});
				spr.setRotation(sf::degrees(static_cast<float>(d.rot)));
				spr.setColor(d.tint);
				target.draw(spr, states);
			};
			for (const WaterDraw& b : m_coralBudDraws)
				drawOverlay(b);
			for (const WaterDraw& b : m_coralBudFreeDraws)
				drawOverlay(b);
			for (const WaterDraw& c : m_coralDraws)
				drawOverlay(c);
			for (const WaterDraw& m : m_trapMonsterDraws)
				drawOverlay(m);
			for (const WaterDraw& t : m_trapCageDraws)
				drawOverlay(t);
			for (const WaterDraw& o : m_trapOpenDraws)
				drawOverlay(o);
			for (const WaterDraw& q : m_quasarBodyDraws)
				drawOverlay(q);
		}
		catch (...) {
		}
	}
	sf::RenderStates noShaderStates = states;
	noShaderStates.shader = nullptr;
	// Magma overheat: Jim-masked multiply red (only opaque player pixels), then fire on top.
	if (m_jimMagmaHeat >= Cave::Entity::Jim::MAGMA_HEAT_STAGE1
		&& inBounds(m_jimIndex)
		&& getEntityType(m_jimIndex) == Cave::Entity::Type::Jim) {
		const int tex = caveEntities[m_jimIndex].getCurrentTextureIndex();
		if (tex != Cave::Entity::NO_TEXTURE_INDEX
			&& Cave::Entity::Jim::isJimTexture(tex)) {
			try {
				const sf::Texture& tiles =
					m_game->imageManager.getTexture(Image::Texture::CaveTiles);
				const int cols = static_cast<int>(tiles.getSize().x) / 32;
				const int tx = (cols > 0) ? (tex % cols) : 0;
				const int ty = (cols > 0) ? (tex / cols) : 0;
				// Result = Src*Dst*SrcA + Dst*(1-SrcA): multiply Jim, leave background alone.
				const sf::BlendMode jimMultiply(
					sf::BlendMode::Factor::DstColor,
					sf::BlendMode::Factor::OneMinusSrcAlpha,
					sf::BlendMode::Equation::Add,
					sf::BlendMode::Factor::Zero,
					sf::BlendMode::Factor::One,
					sf::BlendMode::Equation::Add);
				const sf::Color mulColor =
					(m_jimMagmaHeat >= Cave::Entity::Jim::MAGMA_HEAT_STAGE2)
					? sf::Color(255, 40, 24)
					: sf::Color(255, 150, 130);
				sf::Sprite redWash(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				redWash.setPosition(m_jimMagmaFireDrawPos);
				redWash.setColor(mulColor);
				sf::RenderStates mulStates = noShaderStates;
				mulStates.blendMode = jimMultiply;
				target.draw(redWash, mulStates);
			}
			catch (...) {
			}
		}
	}
	if (m_jimMagmaFireDrawFrame >= 0
		&& m_jimMagmaFireDrawFrame < Cave::Entity::Jim::MAGMA_FIRE_FRAME_COUNT) {
		try {
			const sf::Texture& fireTex =
				m_game->imageManager.getTexture(Image::Texture::CaveFireOverlay);
			const int fy = m_jimMagmaFireDrawFrame * 32;
			sf::Sprite fire(fireTex,
				sf::IntRect(sf::Vector2i(0, fy), sf::Vector2i(32, 32)));
			fire.setPosition(m_jimMagmaFireDrawPos);
			target.draw(fire, noShaderStates);
		}
		catch (...) {
			// Overlay texture missing — skip without breaking the frame.
		}
	}
	// Snow freeze: light blue layer over Jim (luminance curve spares black outline).
	if ((m_jimFreezeCold >= Cave::Entity::Jim::FREEZE_COLD_STAGE1 || m_jimFreezeLockFrames > 0)
		&& inBounds(m_jimIndex)
		&& getEntityType(m_jimIndex) == Cave::Entity::Type::Jim) {
		const int tex = caveEntities[m_jimIndex].getCurrentTextureIndex();
		if (tex != Cave::Entity::NO_TEXTURE_INDEX
			&& Cave::Entity::Jim::isJimTexture(tex)) {
			try {
				static sf::Shader freezeTint;
				static bool freezeTintReady = false;
				static bool freezeTintTried = false;
				if (!freezeTintTried) {
					freezeTintTried = true;
					freezeTintReady = freezeTint.loadFromFile(
						"./assets/shaders/jim_freeze_tint.frag",
						sf::Shader::Type::Fragment);
				}
				if (freezeTintReady) {
					const sf::Texture& tiles =
						m_game->imageManager.getTexture(Image::Texture::CaveTiles);
					const int cols = static_cast<int>(tiles.getSize().x) / 32;
					const int tx = (cols > 0) ? (tex % cols) : 0;
					const int ty = (cols > 0) ? (tex / cols) : 0;
					const bool stage2 = m_jimFreezeCold >= Cave::Entity::Jim::FREEZE_COLD_STAGE2
						|| m_jimFreezeLockFrames > 0;
					// Soft cyan light; alpha is overall strength (shader multiplies by lum curve).
					const sf::Glsl::Vec4 wash = stage2
						? sf::Glsl::Vec4(0.55f, 0.82f, 1.0f, 0.48f)
						: sf::Glsl::Vec4(0.62f, 0.88f, 1.0f, 0.28f);
					freezeTint.setUniform("texture", sf::Shader::CurrentTexture);
					freezeTint.setUniform("wash", wash);
					sf::Sprite blueWash(tiles,
						sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
					blueWash.setPosition(m_jimFreezeDrawPos);
					sf::RenderStates washStates = noShaderStates;
					washStates.shader = &freezeTint;
					washStates.blendMode = sf::BlendAlpha;
					target.draw(blueWash, washStates);
				}
			}
			catch (...) {
			}
		}
	}
	if (m_jimFreezeDrawFrame >= 0
		&& m_jimFreezeDrawFrame < Cave::Entity::Jim::FREEZE_OVERLAY_FRAME_COUNT) {
		try {
			const sf::Texture& freezeTex =
				m_game->imageManager.getTexture(Image::Texture::CaveFreezeOverlay);
			const int fy = m_jimFreezeDrawFrame * 32;
			sf::Sprite frost(freezeTex,
				sf::IntRect(sf::Vector2i(0, fy), sf::Vector2i(32, 32)));
			frost.setPosition(m_jimFreezeDrawPos);
			target.draw(frost, noShaderStates);
		}
		catch (...) {
		}
	}
	// Jimlin magma fire / snow freeze overlays (same strips as Jim).
	if (!m_jimlinClimateDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			static sf::Shader freezeTint;
			static bool freezeTintReady = false;
			static bool freezeTintTried = false;
			if (!freezeTintTried) {
				freezeTintTried = true;
				freezeTintReady = freezeTint.loadFromFile(
					"./assets/shaders/jim_freeze_tint.frag",
					sf::Shader::Type::Fragment);
			}
			const sf::BlendMode jimMultiply(
				sf::BlendMode::Factor::DstColor,
				sf::BlendMode::Factor::OneMinusSrcAlpha,
				sf::BlendMode::Equation::Add,
				sf::BlendMode::Factor::Zero,
				sf::BlendMode::Factor::One,
				sf::BlendMode::Equation::Add);

			for (const JimlinClimate& c : m_jimlinClimateDraws) {
				if (!inBounds(c.cell) || !Cave::Entity::isJimlin(getEntityType(c.cell)))
					continue;
				const int tex = caveEntities[static_cast<size_t>(c.cell)].getCurrentTextureIndex();
				if (tex == Cave::Entity::NO_TEXTURE_INDEX || cols <= 0) continue;
				const int tx = tex % cols;
				const int ty = tex / cols;

				if (c.magmaHeat >= Cave::Entity::Jim::MAGMA_HEAT_STAGE1) {
					const sf::Color mulColor =
						(c.magmaHeat >= Cave::Entity::Jim::MAGMA_HEAT_STAGE2)
						? sf::Color(255, 40, 24)
						: sf::Color(255, 150, 130);
					sf::Sprite redWash(tiles,
						sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
					redWash.setPosition(c.drawPos);
					redWash.setColor(mulColor);
					sf::RenderStates mulStates = noShaderStates;
					mulStates.blendMode = jimMultiply;
					target.draw(redWash, mulStates);
				}
				if (c.fireDrawFrame >= 0
					&& c.fireDrawFrame < Cave::Entity::Jim::MAGMA_FIRE_FRAME_COUNT) {
					const sf::Texture& fireTex =
						m_game->imageManager.getTexture(Image::Texture::CaveFireOverlay);
					sf::Sprite fire(fireTex,
						sf::IntRect(sf::Vector2i(0, c.fireDrawFrame * 32), sf::Vector2i(32, 32)));
					fire.setPosition(c.drawPos);
					target.draw(fire, noShaderStates);
				}
				if ((c.freezeCold >= Cave::Entity::Jim::FREEZE_COLD_STAGE1 || c.freezeLock > 0)
					&& freezeTintReady) {
					const bool stage2 = c.freezeCold >= Cave::Entity::Jim::FREEZE_COLD_STAGE2
						|| c.freezeLock > 0;
					const sf::Glsl::Vec4 wash = stage2
						? sf::Glsl::Vec4(0.55f, 0.82f, 1.0f, 0.48f)
						: sf::Glsl::Vec4(0.62f, 0.88f, 1.0f, 0.28f);
					freezeTint.setUniform("texture", sf::Shader::CurrentTexture);
					freezeTint.setUniform("wash", wash);
					sf::Sprite blueWash(tiles,
						sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
					blueWash.setPosition(c.drawPos);
					sf::RenderStates washStates = noShaderStates;
					washStates.shader = &freezeTint;
					washStates.blendMode = sf::BlendAlpha;
					target.draw(blueWash, washStates);
				}
				if (c.freezeDrawFrame >= 0
					&& c.freezeDrawFrame < Cave::Entity::Jim::FREEZE_OVERLAY_FRAME_COUNT) {
					const sf::Texture& freezeTex =
						m_game->imageManager.getTexture(Image::Texture::CaveFreezeOverlay);
					sf::Sprite frost(freezeTex,
						sf::IntRect(sf::Vector2i(0, c.freezeDrawFrame * 32),
							sf::Vector2i(32, 32)));
					frost.setPosition(c.drawPos);
					target.draw(frost, noShaderStates);
				}
			}
		}
		catch (...) {
		}
	}
	// Impact frost (frames 0–1), then fallables / freeze occupants (monsters +
	// freeze-immune passers like Soul) redrawn on top so frost stays underlaid.
	if (!m_impactFreezeZoneDraws.empty()) {
		try {
			const sf::Texture& freezeTex =
				m_game->imageManager.getTexture(Image::Texture::CaveFreezeOverlay);
			for (const WaterDraw& d : m_impactFreezeZoneDraws) {
				const int frame = std::clamp(d.frame, 0, Cave::Entity::Jim::FREEZE_OVERLAY_FRAME_COUNT - 1);
				sf::Sprite frost(freezeTex,
					sf::IntRect(sf::Vector2i(0, frame * 32), sf::Vector2i(32, 32)));
				frost.setPosition({ d.x, d.y });
				target.draw(frost, noShaderStates);
			}
		}
		catch (...) {
		}
	}
	if (!m_impactFreezeFallableOverdraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			auto drawTex = [&](int tex, float x, float y, sf::Color tint) {
				if (tex < 0 || cols <= 0) return;
				const int tx = tex % cols;
				const int ty = tex / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setPosition({ x, y });
				spr.setColor(tint);
				target.draw(spr, noShaderStates);
			};
			for (const MonsterFreezeDraw& d : m_impactFreezeFallableOverdraws) {
				if (d.tex < 0) continue;
				if ((d.genomLook & Cave::Entity::Genom::LOOK_VALID) != 0) {
					int layers[Cave::Entity::Genom::LAYER_COUNT];
					Cave::Entity::Genom::layerTextures(d.genomLook, d.genomFrame, layers);
					for (int i = 0; i < Cave::Entity::Genom::LAYER_COUNT; ++i) {
						if (layers[i] == Cave::Entity::NO_TEXTURE_INDEX) continue;
						sf::Color tint = Cave::Entity::Genom::layerTint(d.genomLook, i);
						tint.a = 255; // overdraw without tint.frag highlight flag
						drawTex(layers[i], d.x, d.y, tint);
					}
				}
				else {
					drawTex(d.tex, d.x, d.y, sf::Color::White);
				}
			}
		}
		catch (...) {
		}
	}
	if (!m_impactMonsterFreezeDraws.empty()) {
		try {
			static sf::Shader freezeTint;
			static bool freezeTintReady = false;
			static bool freezeTintTried = false;
			if (!freezeTintTried) {
				freezeTintTried = true;
				freezeTintReady = freezeTint.loadFromFile(
					"./assets/shaders/jim_freeze_tint.frag",
					sf::Shader::Type::Fragment);
			}
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			const sf::Texture* freezeTex = nullptr;
			try {
				freezeTex = &m_game->imageManager.getTexture(Image::Texture::CaveFreezeOverlay);
			}
			catch (...) {
				freezeTex = nullptr;
			}
			const int frostPair = 2 + ((static_cast<int>(globalCounter)
				/ Cave::Entity::Jim::FREEZE_OVERLAY_ANIM_DIV) % 2);
			const sf::Glsl::Vec4 wash(0.55f, 0.82f, 1.0f, 0.48f);
			auto drawWashTex = [&](int tex, float x, float y) {
				if (!freezeTintReady || tex < 0) return;
				const int tx = (cols > 0) ? (tex % cols) : 0;
				const int ty = (cols > 0) ? (tex / cols) : 0;
				freezeTint.setUniform("texture", sf::Shader::CurrentTexture);
				freezeTint.setUniform("wash", wash);
				sf::Sprite blueWash(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				blueWash.setPosition({ x, y });
				sf::RenderStates washStates = noShaderStates;
				washStates.shader = &freezeTint;
				washStates.blendMode = sf::BlendAlpha;
				target.draw(blueWash, washStates);
			};
			for (const MonsterFreezeDraw& d : m_impactMonsterFreezeDraws) {
				if (d.tex < 0) continue;
				// Genom: wash every look layer so the blue covers the full silhouette.
				if ((d.genomLook & Cave::Entity::Genom::LOOK_VALID) != 0) {
					int layers[Cave::Entity::Genom::LAYER_COUNT];
					Cave::Entity::Genom::layerTextures(d.genomLook, d.genomFrame, layers);
					for (int i = 0; i < Cave::Entity::Genom::LAYER_COUNT; ++i) {
						if (layers[i] == Cave::Entity::NO_TEXTURE_INDEX) continue;
						drawWashTex(layers[i], d.x, d.y);
					}
				}
				else {
					drawWashTex(d.tex, d.x, d.y);
				}
				if (freezeTex) {
					sf::Sprite frost(*freezeTex,
						sf::IntRect(sf::Vector2i(0, frostPair * 32), sf::Vector2i(32, 32)));
					frost.setPosition({ d.x, d.y });
					target.draw(frost, noShaderStates);
				}
			}
		}
		catch (...) {
		}
	}
	// Surface elixir is drawn after cave post-FX (drawElixirSurfaceOverlays) so
	// color / distort waves do not affect the strip.
	m_cosmicRenderer.render(target, states);
	if (!m_gravelBreakDraws.empty()) {
		try {
			const sf::Texture& breakTex =
				m_game->imageManager.getTexture(Image::Texture::CaveBreakOverlay);
			for (const WaterDraw& g : m_gravelBreakDraws) {
				if (g.frame < 0 || g.frame >= Cave::Entity::Gravel::OVERLAY_FRAMES)
					continue;
				if (g.ow <= 0 || g.oh <= 0) continue;
				const int fy = g.frame * 32;
				sf::Sprite crack(breakTex,
					sf::IntRect(
						sf::Vector2i(g.tox, fy + g.toy),
						sf::Vector2i(g.tow, g.toh)));
				crack.setPosition({ g.x + static_cast<float>(g.ox), g.y + static_cast<float>(g.oy) });
				target.draw(crack, noShaderStates);
			}
		}
		catch (...) {
		}
	}
	auto drawParasiteOverlayAt = [&](int hostIndex, int overlayFrame, sf::RenderTarget& dst) {
		if (!inBounds(hostIndex) || overlayFrame < 0
			|| overlayFrame >= Cave::Entity::Parasite::OVERLAY_FRAMES)
			return;
		const Cave::Entity::Base& hostEnt = caveEntities[hostIndex];
		const int hx = hostIndex % width;
		const int hy = hostIndex / width;
		int px = hx * 32;
		int py = hy * 32;
		if (hostEnt.isTransitioning()) {
			const int disp = hostEnt.getTransitionDisplacement();
			switch (hostEnt.getTransitionDirection()) {
			case Cave::Entity::Direction::RIGHT: px = hx * 32 + disp - 32; break;
			case Cave::Entity::Direction::LEFT:  px = hx * 32 + 32 - disp; break;
			case Cave::Entity::Direction::DOWN:  py = hy * 32 + disp - 32; break;
			case Cave::Entity::Direction::UP:    py = hy * 32 + 32 - disp; break;
			default: break;
			}
		}
		bool useRightStrip = false;
		bool faceLeft = false;
		const int hostTex = hostEnt.getCurrentTextureIndex();
		const Cave::Entity::Type hostType = hostEnt.getType();
		const bool sliding = hostEnt.isTransitioning()
			&& (hostEnt.isIntoTransition() || hostEnt.isPushTransition());
		bool pushPose = false;
		if (hostType == Cave::Entity::Type::Jim) {
			pushPose = Cave::Entity::Jim::isJimPushTexture(hostTex);
			if (sliding || pushPose) {
				useRightStrip = true;
				if (sliding) {
					const Cave::Entity::Direction d = hostEnt.getTransitionDirection();
					if (d == Cave::Entity::Direction::LEFT)
						faceLeft = true;
					else if (d == Cave::Entity::Direction::RIGHT)
						faceLeft = false;
					else
						faceLeft = (getEntityFacing(hostIndex) == Cave::Entity::Facing::LEFT);
				}
				else {
					faceLeft = Cave::Entity::Jim::isJimPushLeftTexture(hostTex)
						|| getEntityFacing(hostIndex) == Cave::Entity::Facing::LEFT;
				}
			}
		}
		else if (Cave::Entity::isJimlin(hostType)) {
			const Cave::Entity::Type look = jimlinLook(hostIndex);
			const int pushR = Cave::Entity::Jimlin::pushRightBase(look);
			const int pushL = Cave::Entity::Jimlin::pushLeftBase(look);
			pushPose = (hostTex >= pushR && hostTex < pushR + Cave::Entity::Jimlin::PUSH_COUNT)
				|| (hostTex >= pushL && hostTex < pushL + Cave::Entity::Jimlin::PUSH_COUNT);
			if (sliding || pushPose) {
				useRightStrip = true;
				if (sliding) {
					const Cave::Entity::Direction d = hostEnt.getTransitionDirection();
					if (d == Cave::Entity::Direction::LEFT)
						faceLeft = true;
					else if (d == Cave::Entity::Direction::RIGHT)
						faceLeft = false;
					else
						faceLeft = (getEntityFacing(hostIndex) == Cave::Entity::Facing::LEFT);
				}
				else {
					faceLeft = (hostTex >= pushL && hostTex < pushL + Cave::Entity::Jimlin::PUSH_COUNT)
						|| jimlinPushLeft(hostIndex)
						|| getEntityFacing(hostIndex) == Cave::Entity::Facing::LEFT;
				}
			}
		}
		const Image::Texture texId = useRightStrip
			? Image::Texture::CaveParasiteOverlayRight
			: Image::Texture::CaveParasiteOverlay;
		const sf::Texture& parasiteTex = m_game->imageManager.getTexture(texId);
		const int fy = overlayFrame * 32;
		sf::Sprite parasite(parasiteTex,
			sf::IntRect(sf::Vector2i(0, fy), sf::Vector2i(32, 32)));
		if (faceLeft) {
			parasite.setScale({ -1.f, 1.f });
			parasite.setPosition({ static_cast<float>(px) + 32.f, static_cast<float>(py) });
		}
		else {
			parasite.setPosition({ static_cast<float>(px), static_cast<float>(py) });
		}
		dst.draw(parasite, noShaderStates);
	};

	if (m_jimParasiteOverlayFrame >= 0
		&& m_jimParasiteOverlayFrame < Cave::Entity::Parasite::OVERLAY_FRAMES) {
		try {
			if (inBounds(m_jimIndex) && getEntityType(m_jimIndex) == Cave::Entity::Type::Jim)
				drawParasiteOverlayAt(m_jimIndex, m_jimParasiteOverlayFrame, target);
		}
		catch (...) {
		}
	}
	// Jimlin infestation overlays (no screen filter — that stays player-only).
	if (!m_jimlinParasiteFrames.empty()) {
		try {
			const int jimlinOverlayFrame =
				(static_cast<int>(globalCounter) / 8) % Cave::Entity::Parasite::OVERLAY_FRAMES;
			for (int i = 0; i < width * height; ++i) {
				if (i >= static_cast<int>(m_jimlinParasiteFrames.size())) break;
				if (m_jimlinParasiteFrames[static_cast<size_t>(i)] <= 0) continue;
				if (!Cave::Entity::isJimlin(getEntityType(i))) continue;
				drawParasiteOverlayAt(i, jimlinOverlayFrame, target);
			}
		}
		catch (...) {
		}
	}
	if (!m_breathDraws.empty()) {
		try {
			const sf::Texture& breathTex =
				m_game->imageManager.getTexture(Image::Texture::CaveBreathOverlay);
			for (const WaterDraw& b : m_breathDraws) {
				if (b.frame < 0 || b.frame >= Cave::Entity::Jim::BREATH_OVERLAY_COUNT)
					continue;
				sf::Sprite breath(breathTex,
					sf::IntRect(sf::Vector2i(0, b.frame * 32), sf::Vector2i(32, 32)));
				breath.setPosition({ b.x, b.y });
				target.draw(breath, states);
			}
		}
		catch (...) {
		}
	}
	// Water above coral / buds / player / monsters / cosmic overlays.
	drawWaterOverlays(target, states);
	// Restamp gates / locks above Space/water/occupants so transparent frames show
	// through and water wave FX (mask-skipped) cannot distort them.
	if (!m_gateDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (const WaterDraw& g : m_gateDraws) {
				if (g.frame < 0 || cols <= 0) continue;
				const int tx = g.frame % cols;
				const int ty = g.frame / cols;
				sf::Sprite gate(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				gate.setPosition({ g.x, g.y });
				target.draw(gate, states);
			}
		}
		catch (...) {
		}
	}
	// Quasar beams sit above tiles, monsters, water, and gates.
	if (!m_quasarBeamDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (const WaterDraw& d : m_quasarBeamDraws) {
				if (d.frame < 0 || cols <= 0) continue;
				const int tx = d.frame % cols;
				const int ty = d.frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setOrigin({ 16.f, 16.f });
				spr.setPosition({ d.x + 16.f, d.y + 16.f });
				spr.setRotation(sf::degrees(static_cast<float>(d.rot)));
				spr.setColor(d.tint);
				target.draw(spr, noShaderStates);
			}
		}
		catch (...) {
		}
	}
	// Sentinel protect bubbles above monsters / beams.
	if (!m_sentinelBubbleDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (const WaterDraw& d : m_sentinelBubbleDraws) {
				if (d.frame < 0 || cols <= 0) continue;
				const int tx = d.frame % cols;
				const int ty = d.frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setPosition({ d.x, d.y });
				spr.setColor(d.tint);
				target.draw(spr, noShaderStates);
			}
		}
		catch (...) {
		}
	}
	// Viro infest one-shot overlay above the riding sprite / host.
	if (!m_viroInfestDraws.empty()) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (const WaterDraw& d : m_viroInfestDraws) {
				if (d.frame < 0 || cols <= 0) continue;
				const int tx = d.frame % cols;
				const int ty = d.frame / cols;
				sf::Sprite spr(tiles,
					sf::IntRect(sf::Vector2i(tx * 32, ty * 32), sf::Vector2i(32, 32)));
				spr.setPosition({ d.x, d.y });
				spr.setColor(d.tint);
				target.draw(spr, noShaderStates);
			}
		}
		catch (...) {
		}
	}
	// Load/end (spawn, death cover, respawn) tiles are drawn by Game after cave
	// post-FX so water/parasite waves do not distort them.
	if (m_showInvincibleText) {
		m_invincibleText.render(target, noShaderStates);
	}
	if (m_showPyrobeText) {
		m_pyrobeText.render(target, noShaderStates);
	}
	if (m_showLapisText) {
		m_lapisText.render(target, noShaderStates);
	}
	// Delivery uses a normal into-slide; Questo stays drawn above that tile.
	if (!m_questoCover.empty() && width > 0) {
		try {
			const sf::Texture& tiles =
				m_game->imageManager.getTexture(Image::Texture::CaveTiles);
			const int cols = static_cast<int>(tiles.getSize().x) / 32;
			for (int i = 0; i < static_cast<int>(m_questoCover.size()); ++i) {
				if (m_questoCover[static_cast<size_t>(i)].getType() != Cave::Entity::Type::Questo)
					continue;
				const int qf = m_questoCover[static_cast<size_t>(i)].getCurrentTextureIndex();
				if (qf < 0 || cols <= 0) continue;
				sf::Sprite quest(tiles,
					sf::IntRect(sf::Vector2i((qf % cols) * 32, (qf / cols) * 32), sf::Vector2i(32, 32)));
				quest.setPosition({
					static_cast<float>((i % width) * 32),
					static_cast<float>((i / width) * 32) });
				target.draw(quest, noShaderStates);
			}
		}
		catch (...) {
		}
	}
	for (int i = 0; i < static_cast<int>(m_playerNameText.size()); ++i) {
		if (i < static_cast<int>(m_showPlayerName.size()) && m_showPlayerName[static_cast<size_t>(i)])
			m_playerNameText[static_cast<size_t>(i)].render(target, noShaderStates);
	}
}