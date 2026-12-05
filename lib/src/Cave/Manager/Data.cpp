#include "Cave/Manager/Data.h"

Cave::Entity::Base Cave::Data::getTileEntity(const char& tile) {
	// tileData is vector<char>; IDs >= 128 are negative as signed char — decode as unsigned.
	const unsigned char id = static_cast<unsigned char>(tile);
	if (id >= 196 && id <= 207)
		return Cave::Entity::SingerBlock(static_cast<int>(id) - 196);
	switch (id) {
	case 0:  return Cave::Entity::Space();
	case 1:  return Cave::Entity::Dirt();
	case 2:  return Cave::Entity::Boulder();
	case 3:  return Cave::Entity::Diamond();
	case 4:  return Cave::Entity::Wall();
	case 5:  return Cave::Entity::SolidWall();
	case 7:  return Cave::Entity::Protozo();
	case 8:  return Cave::Entity::CaveGull();
	case 9:  return Cave::Entity::Amoeba();
	case 12: return Cave::Entity::MagicWallActive();
	case 13: return Cave::Entity::StartDoor();
	case 14: return Cave::Entity::ExitDoor();
	case 15: return Cave::Entity::HorizontalWallPlaceholder();
	case 16: return Cave::Entity::Detonator();
	case 17: return Cave::Entity::TNT();
	case 18: return Cave::Entity::Bomb();
	case 19: return Cave::Entity::TubeHorizontal();
	case 20: return Cave::Entity::TubeVertical();
	case 21: return Cave::Entity::TubeCross();
	case 22: return Cave::Entity::TubeRight();
	case 23: return Cave::Entity::TubeLeft();
	case 24: return Cave::Entity::TubeUp();
	case 25: return Cave::Entity::TubeDown();
	case 26: return Cave::Entity::FragileDiamond();
	case 27: return Cave::Entity::Eater();
	case 28: return Cave::Entity::Aggressor();
	case 30: return Cave::Entity::VerticalWallPlaceholder();
	case 31: return Cave::Entity::Plasma();
	case 32: return Cave::Entity::Cilia();
	case 33: return Cave::Entity::Ore();
	case 34: return Cave::Entity::Spinner();
	case 35: return Cave::Entity::BoulderEater();
	case 36: return Cave::Entity::Tetrapus();
	case 37: return Cave::Entity::Binocule();
	case 38: return Cave::Entity::Creep();
	case 39: return Cave::Entity::Sludg();
	case 40: return Cave::Entity::SaturatedSludg();
	case 41: return Cave::Entity::Glutton();
	case 42: return Cave::Entity::HollowDiamond();
	case 43: return Cave::Entity::TimeBomb();
	case 44: return Cave::Entity::Pyram();
	case 45: return Cave::Entity::Ruby();
	case 46: return Cave::Entity::MagicBoulder();
	case 47: return Cave::Entity::Puffer();
	case 48: return Cave::Entity::Blob();
	case 49: return Cave::Entity::Portal();
	case 50: return Cave::Entity::Mole();
	case 51: return Cave::Entity::Fan();
	case 52: return Cave::Entity::Angel();
	case 53: return Cave::Entity::Charger();
	case 54: return Cave::Entity::Well();
	case 55: return Cave::Entity::Chum();
	case 56: return Cave::Entity::GallopQueen();
	case 57: return Cave::Entity::GallopEgg();
	case 58: return Cave::Entity::Gallop();
	case 59: return Cave::Entity::Pegul(Cave::Entity::Type::PegulNormo);
	case 60: return Cave::Entity::Pegul(Cave::Entity::Type::PegulFatto);
	case 61: return Cave::Entity::Pegul(Cave::Entity::Type::PegulTallo);
	case 62: return Cave::Entity::Pegul(Cave::Entity::Type::PegulBieye);
	case 63: return Cave::Entity::Pegul(Cave::Entity::Type::PegulTrieye);
	case 64: return Cave::Entity::Fusion(Cave::Entity::Type::Fusion1);
	case 65: return Cave::Entity::Fusion(Cave::Entity::Type::Fusion2);
	case 66: return Cave::Entity::Fusion(Cave::Entity::Type::Fusion3);
	case 67: return Cave::Entity::Fusion(Cave::Entity::Type::Fusion4);
	case 70: return Cave::Entity::Fusion(Cave::Entity::Type::Fusion5);
	case 71: return Cave::Entity::Chaos();
	case 68: return Cave::Entity::Gate();
	case 69: return Cave::Entity::Gate(true);
	case 72: return Cave::Entity::JimlinShipInactive();
	case 73: return Cave::Entity::Jimlin(Cave::Entity::Type::Jimlin1);
	case 74: return Cave::Entity::Jimlin(Cave::Entity::Type::Jimlin2);
	case 75: return Cave::Entity::Jimlin(Cave::Entity::Type::Jimlin3);
	case 76: return Cave::Entity::JimlinBlock();
	case 77: return Cave::Entity::Jimlin(Cave::Entity::Type::Jimlin4);
	case 78: return Cave::Entity::Jimlin(Cave::Entity::Type::JimlinKing);
	case 79: return Cave::Entity::PrivateGate();
	case 80: return Cave::Entity::VaultButton();
	case 81: return Cave::Entity::KingShipInactive();
	case 82: return Cave::Entity::Cosmic(Cave::Entity::Type::Singularity);
	case 83: return Cave::Entity::Cosmic(Cave::Entity::Type::Ostia);
	case 84: return Cave::Entity::Cosmic(Cave::Entity::Type::Murus);
	case 85: return Cave::Entity::Cosmic(Cave::Entity::Type::Tera);
	case 86: return Cave::Entity::Cosmic(Cave::Entity::Type::Vitus);
	case 87: return Cave::Entity::Cosmic(Cave::Entity::Type::Adama);
	case 88: return Cave::Entity::Cosmic(Cave::Entity::Type::Terminus);
	case 89: return Cave::Entity::Cosmic(Cave::Entity::Type::Initia);
	case 90: return Cave::Entity::Cosmic(Cave::Entity::Type::Nihilus);
	case 91: return Cave::Entity::JimlinDock();
	case 92: return Cave::Entity::Magma();
	case 93: return Cave::Entity::HotBoulder();
	case 94: return Cave::Entity::Lava();
	case 95: return Cave::Entity::Pyrozo();
	case 96: return Cave::Entity::Hellgull();
	case 97: return Cave::Entity::Charia();
	case 98: return Cave::Entity::Pyrozo(Cave::Entity::Type::PyrozoExtinguished);
	case 99: return Cave::Entity::ObsidianWall();
	case 100: return Cave::Entity::ObsidianWallCracked();
	case 101: return Cave::Entity::Worm();
	case 102: return Cave::Entity::WormBody();
	case 103: return Cave::Entity::HotBoulderEater();
	case 104: return Cave::Entity::Pyrobe();
	case 105: return Cave::Entity::Predator();
	case 106: return Cave::Entity::Plankton();
	case 107: return Cave::Entity::Macow();
	case 108: return Cave::Entity::MacowEgg();
	case 109: return Cave::Entity::Moss();
	case 110: return Cave::Entity::MacowEggCooked();
	case 111: return Cave::Entity::Caterpillar();
	case 112: return Cave::Entity::Butterfly();
	case 113: return Cave::Entity::Chrysalis();
	case 114: return Cave::Entity::Jelly();
	case 115: return Cave::Entity::MossyBoulder();
	case 116: return Cave::Entity::TrapEmpty();
	case 117: return Cave::Entity::TrapFull();
	case 118: return Cave::Entity::Mimic();
	case 119: return Cave::Entity::Shade();
	case 120: return Cave::Entity::Grouper();
	case 121: return Cave::Entity::Genom();
	case 122: return Cave::Entity::Landmine();
	case 123: return Cave::Entity::GenomEgg();
	case 124: return Cave::Entity::Compressor();
	case 125: return Cave::Entity::HiveMatriarch();
	case 126: return Cave::Entity::HiveLarva();
	case 127: return Cave::Entity::HiveWall();
	case 128: return Cave::Entity::HiveMatriarchWall();
	case 129: return Cave::Entity::HiveNurseryWall();
	case 130: return Cave::Entity::HiveServant();
	case 131: return Cave::Entity::HiveCollector();
	case 132: return Cave::Entity::HiveHunter();
	case 133: return Cave::Entity::HiveBuilder();
	case 134: return Cave::Entity::HiveGuard();
	case 135: return Cave::Entity::HiveDigger();
	case 136: return Cave::Entity::HiveStorageWall();
	case 137: return Cave::Entity::HiveLivingWall();
	case 138: return Cave::Entity::Water();
	case 139: return Cave::Entity::Fish();
	case 140: return Cave::Entity::Coral();
	case 141: return Cave::Entity::CoralBud();
	case 142: return Cave::Entity::Parasite();
	case 143: return Cave::Entity::Lock();
	case 144: return Cave::Entity::Key();
	case 145: return Cave::Entity::Gravel();
	case 146: return Cave::Entity::Spinel();
	case 147: return Cave::Entity::Hourglass();
	case 148: return Cave::Entity::Emerald();
	case 149: return Cave::Entity::Lapis();
	case 150: return Cave::Entity::Agent();
	case 151: return Cave::Entity::Rose(Cave::Entity::Direction::UP);
	case 152: return Cave::Entity::RoseFly();
	case 153: return Cave::Entity::Rose(Cave::Entity::Direction::RIGHT);
	case 154: return Cave::Entity::Rose(Cave::Entity::Direction::LEFT);
	case 155: return Cave::Entity::Rose(Cave::Entity::Direction::DOWN);
	case 156: return Cave::Entity::Puppeteer();
	case 157: return Cave::Entity::Squipus();
	case 158: return Cave::Entity::Buildit();
	case 159: return Cave::Entity::Patrol();
	case 160: return Cave::Entity::Quasar();
	case 161: return Cave::Entity::Sentinel();
	case 162: return Cave::Entity::Viro();
	case 163: return Cave::Entity::Shelled();
	case 164: return Cave::Entity::Shelled::bare();
	case 165: return Cave::Entity::Snow();
	case 166: return Cave::Entity::SnowBoulder();
	case 167: return Cave::Entity::Yeti();
	case 168: return Cave::Entity::Sleeper();
	case 169: return Cave::Entity::SnowStorm();
	case 170: return Cave::Entity::Nebula();
	case 171: return Cave::Entity::NebulaRegen();
	case 172: return Cave::Entity::Elixir();
	case 173: return Cave::Entity::Soul();
	case 174: return Cave::Entity::Funnel();
	case 175: return Cave::Entity::FunnelCrazed();
	case 176: return Cave::Entity::Mesmer();
	case 177: return Cave::Entity::Paragon();
	case 178: return Cave::Entity::Zohal();
	case 179: return Cave::Entity::Sand();
	case 180: return Cave::Entity::Molder();
	case 181: return Cave::Entity::SoulBullet();
	case 182: return Cave::Entity::Radiozo();
	case 183: return Cave::Entity::HeavenGull();
	case 184: return Cave::Entity::Hydran();
	case 185: return Cave::Entity::Shale(0);
	case 186: return Cave::Entity::Buoya();
	case 187: return Cave::Entity::Pet();
	case 188: return Cave::Entity::Stone();
	case 192: return Cave::Entity::Flipflop();
	case 193: return Cave::Entity::Questo();
	case 194: return Cave::Entity::SingerDoor();
	case 195: return Cave::Entity::Singer();
	// Shale rotation variants (same type; facing baked into tile id like Rose).
	case 189: return Cave::Entity::Shale(90);
	case 190: return Cave::Entity::Shale(180);
	case 191: return Cave::Entity::Shale(270);
	default:
		return Cave::Entity::Space();
	}
}

bool Cave::Data::isStartDoor(const char& tile) {
	return tile == 13;
}

unsigned char Cave::Data::getTileId(Cave::Entity::Type type) {
	using T = Cave::Entity::Type;
	switch (type) {
	case T::Space: return 0;
	case T::Dirt: return 1;
	case T::Boulder: return 2;
	case T::Diamond: return 3;
	case T::Wall: return 4;
	case T::SolidWall: return 5;
	case T::Protozo: return 7;
	case T::CaveGull: return 8;
	case T::Amoeba: return 9;
	case T::MagicWallActive:
	case T::MagicWallInactive:
	case T::MagicWallUsed: return 12;
	case T::StartDoor:
	case T::StartDoorOpen: return 13;
	case T::ExitDoor:
	case T::ExitDoorOpen:
	case T::ExitDoorOpening:
	case T::ExitDoorComplete:
	case T::ExitDoorFinished: return 14;
	case T::HorizontalWall:
	case T::HorizontalWallPlaceholder: return 15;
	case T::Detonator:
	case T::DetonatorTriggered:
	case T::DetonatorUsed: return 16;
	case T::TNT: return 17;
	case T::Bomb: return 18;
	case T::TubeHorizontal:
	case T::SolidTubeHorizontal: return 19;
	case T::TubeVertical:
	case T::SolidTubeVertical: return 20;
	case T::TubeCross: return 21;
	case T::TubeRight:
	case T::SolidTubeRight: return 22;
	case T::TubeLeft:
	case T::SolidTubeLeft: return 23;
	case T::TubeUp:
	case T::SolidTubeUp: return 24;
	case T::TubeDown:
	case T::SolidTubeDown: return 25;
	case T::FragileDiamond:
	case T::BreakingFragileDiamond: return 26;
	case T::Eater: return 27;
	case T::Aggressor: return 28;
	case T::VerticalWall:
	case T::VerticalWallPlaceholder: return 30;
	case T::Plasma: return 31;
	case T::Cilia: return 32;
	case T::Ore:
	case T::OreTransformation: return 33;
	case T::Spinner: return 34;
	case T::BoulderEater: return 35;
	case T::Tetrapus: return 36;
	case T::Binocule: return 37;
	case T::Creep: return 38;
	case T::Sludg: return 39;
	case T::SaturatedSludg: return 40;
	case T::Glutton: return 41;
	case T::HollowDiamond: return 42;
	case T::TimeBomb: return 43;
	case T::Pyram: return 44;
	case T::Ruby: return 45;
	case T::MagicBoulder: return 46;
	case T::Puffer:
	case T::PufferBody: return 47;
	case T::Blob: return 48;
	case T::Portal: return 49;
	case T::Mole: return 50;
	case T::Fan: return 51;
	case T::Angel: return 52;
	case T::Charger:
	case T::ChargerBody: return 53;
	case T::Well: return 54;
	case T::Chum: return 55;
	case T::GallopQueen: return 56;
	case T::GallopEgg:
	case T::GallopEggPop: return 57;
	case T::Gallop: return 58;
	case T::PegulNormo: return 59;
	case T::PegulFatto: return 60;
	case T::PegulTallo: return 61;
	case T::PegulBieye: return 62;
	case T::PegulTrieye: return 63;
	case T::Fusion1: return 64;
	case T::Fusion2: return 65;
	case T::Fusion3: return 66;
	case T::Fusion4: return 67;
	case T::Gate: return 68;
	case T::Fusion5: return 70;
	case T::Chaos: return 71;
	case T::JimlinShipInactive:
	case T::JimlinShipActive: return 72;
	case T::Jimlin1: return 73;
	case T::Jimlin2: return 74;
	case T::Jimlin3: return 75;
	case T::JimlinBlock: return 76;
	case T::Jimlin4: return 77;
	case T::JimlinKing: return 78;
	case T::PrivateGate: return 79;
	case T::VaultButton: return 80;
	case T::KingShipInactive:
	case T::KingShipActive: return 81;
	case T::Singularity: return 82;
	case T::Ostia: return 83;
	case T::Murus: return 84;
	case T::Tera: return 85;
	case T::Vitus: return 86;
	case T::Adama: return 87;
	case T::Terminus: return 88;
	case T::Initia: return 89;
	case T::Nihilus: return 90;
	case T::JimlinDock: return 91;
	case T::Magma: return 92;
	case T::HotBoulder:
	case T::HotBoulderCracked: return 93;
	case T::Lava: return 94;
	case T::Pyrozo: return 95;
	case T::Hellgull: return 96;
	case T::Charia: return 97;
	case T::PyrozoExtinguished: return 98;
	case T::ObsidianWall: return 99;
	case T::ObsidianWallCracked: return 100;
	case T::Worm: return 101;
	case T::WormBody: return 102;
	case T::HotBoulderEater: return 103;
	case T::Pyrobe: return 104;
	case T::Predator: return 105;
	case T::Plankton: return 106;
	case T::Macow: return 107;
	case T::MacowEgg:
	case T::MacowEggHatch: return 108;
	case T::Moss: return 109;
	case T::MacowEggCook:
	case T::MacowEggCooked: return 110;
	case T::Caterpillar:
	case T::CaterpillarChrysalize: return 111;
	case T::Butterfly:
	case T::ButterflyRelease: return 112;
	case T::Chrysalis: return 113;
	case T::Jelly: return 114;
	case T::MossyBoulder: return 115;
	case T::TrapEmpty: return 116;
	case T::TrapFull:
	case T::TrapFilling:
	case T::TrapOpen: return 117;
	case T::Mimic:
	case T::MimicTurn: return 118;
	case T::Shade: return 119;
	case T::Grouper: return 120;
	case T::Genom: return 121;
	case T::Landmine: return 122;
	case T::GenomEgg: return 123;
	case T::Compressor: return 124;
	case T::HiveMatriarch: return 125;
	case T::HiveLarva: return 126;
	case T::HiveWall: return 127;
	case T::HiveMatriarchWall: return 128;
	case T::HiveNurseryWall: return 129;
	case T::HiveServant: return 130;
	case T::HiveCollector: return 131;
	case T::HiveHunter: return 132;
	case T::HiveBuilder: return 133;
	case T::HiveGuard: return 134;
	case T::HiveDigger: return 135;
	case T::HiveStorageWall: return 136;
	case T::HiveLivingWall: return 137;
	case T::Water: return 138;
	case T::Fish: return 139;
	case T::Coral: return 140;
	case T::CoralBud: return 141;
	case T::Parasite: return 142;
	case T::Lock: return 143;
	case T::Key: return 144;
	case T::Gravel: return 145;
	case T::Spinel: return 146;
	case T::Hourglass: return 147;
	case T::Emerald: return 148;
	case T::Lapis: return 149;
	case T::Agent: return 150;
	case T::Rose: return 151;
	case T::RoseFly: return 152;
	case T::Puppeteer: return 156;
	case T::Squipus: return 157;
	case T::Buildit: return 158;
	case T::Patrol: return 159;
	case T::Quasar: return 160;
	case T::Sentinel: return 161;
	case T::Viro: return 162;
	case T::Shelled: return 163;
	case T::Snow: return 165;
	case T::SnowBoulder: return 166;
	case T::Yeti: return 167;
	case T::Sleeper: return 168;
	case T::SnowStorm: return 169;
	case T::Nebula: return 170;
	case T::NebulaRegen: return 171;
	case T::Elixir: return 172;
	case T::Soul: return 173;
	case T::Funnel: return 174;
	case T::FunnelCrazed: return 175;
	case T::Mesmer: return 176;
	case T::Paragon: return 177;
	case T::Zohal: return 178;
	case T::Sand: return 179;
	case T::Molder: return 180;
	case T::SoulBullet: return 181;
	case T::Radiozo: return 182;
	case T::HeavenGull: return 183;
	case T::Hydran: return 184;
	case T::Shale: return 185;
	case T::Buoya: return 186;
	case T::Pet: return 187;
	case T::Stone: return 188;
	case T::Flipflop: return 192;
	case T::Questo: return 193;
	case T::SingerDoor: return 194;
	case T::Singer: return 195;
	case T::SingerBlock: return 196;
	default:
		return 0; // Jim, explosions, fire, etc.
	}
}