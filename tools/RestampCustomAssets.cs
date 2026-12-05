// Exact-pixel restamp of custom_assets into tiles.png.
// Uses LockBits / Marshal.Copy only. Never Graphics.DrawImage.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;

class RestampCustomAssets {
    const int TILE = 32;
    const int COLS = 16;

    static string Root;
    static string Custom;
    static string TilesPath;
    static int stamped;
    static int skipped;
    static readonly List<string> log = new List<string>();

    static void Main(string[] args) {
        Root = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, ".."));
        if (!Directory.Exists(Path.Combine(Root, "assets", "custom_assets")))
            Root = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "..", ".."));
        Custom = Path.Combine(Root, "assets", "custom_assets");
        TilesPath = Path.Combine(Root, "assets", "textures", "Cave", "tiles.png");

        if (!Directory.Exists(Custom)) throw new Exception("Missing " + Custom);

        if (args.Length > 0 && args[0] == "--requested") {
            StampRequestedOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--butterfly") {
            StampButterflyOntoCurrent();
            return;
        }
        if (args.Length > 0 && (args[0] == "--metamorph" || args[0] == "--caterpillar")) {
            StampMetamorphOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--jelly") {
            StampJellyOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--mossy-boulder") {
            StampMossyBoulderOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--granite-melt") {
            StampGraniteMeltOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--spinner") {
            StampSpinnerOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--hellgull") {
            StampHellgullOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--trap") {
            StampTrapOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--trap-open") {
            StampTrapOpenOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--mimic") {
            StampMimicOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--shade") {
            StampShadeOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--grouper") {
            StampGrouperOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--genom") {
            StampGenomOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--landmine") {
            StampLandmineOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--compressor") {
            StampCompressorOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--hive") {
            StampHiveOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--hive-jobs") {
            StampHiveJobsOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--hive-hunter") {
            StampHiveHunterOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--water") {
            StampWaterOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--water-explosion") {
            StampWaterExplosionOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--fish") {
            StampFishOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--hive-walls") {
            StampHiveWallsOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--gate") {
            StampGateOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--private-gate") {
            StampPrivateGateOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--coral") {
            StampCoralOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--coral-bud") {
            StampCoralBudOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--parasite") {
            StampParasiteOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--lock-key") {
            StampLockKeyOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--pyrozo-form") {
            StampPyrozoFormOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--gravel") {
            StampGravelOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--bonus-gems") {
            StampBonusGemsOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--lapis") {
            StampLapisOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--agent") {
            StampAgentOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--rose") {
            StampRoseOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--plant-explosion") {
            StampPlantExplosionOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--puppeteer") {
            StampPuppeteerOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--squipus") {
            StampSquipusOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--buildit") {
            StampBuilditOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--patrol") {
            StampPatrolOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--quasar") {
            StampQuasarOntoCurrent();
            return;
        }
        if (args.Length > 0 && (args[0] == "--sentinel" || args[0] == "--sentinal")) {
            StampSentinelOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--viro") {
            StampViroOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--shelled") {
            StampShelledOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--snow") {
            StampSnowOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--snow-boulder") {
            StampSnowBoulderOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--yeti") {
            StampYetiOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--sleeper") {
            StampSleeperOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--snowstorm") {
            StampSnowStormOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--nebula") {
            StampNebulaOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--nebula-regen") {
            StampNebulaRegenOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--elixir") {
            StampElixirOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--soul") {
            StampSoulOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--funnel") {
            StampFunnelOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--mesmer") {
            StampMesmerOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--zohal") {
            StampZohalOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--radiozo") {
            StampRadiozoOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--heavengull") {
            StampHeavenGullOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--hydran") {
            StampHydranOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--shale") {
            StampShaleOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--buoya") {
            StampBuoyaOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--pet") {
            StampPetOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--stone") {
            StampStoneOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--flipflop") {
            StampFlipflopOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--questo") {
            StampQuestoOntoCurrent();
            return;
        }
        if (args.Length > 0 && args[0] == "--singer") {
            StampSingerOntoCurrent();
            return;
        }

        string clean = Path.Combine(Root, "tools", "_restore", "tiles_github_oct3.png");
        if (!File.Exists(clean))
            throw new Exception("Missing clean GitHub tiles: " + clean);

        if (File.Exists(TilesPath)) {
            string blurBak = TilesPath + ".bak_gdi_blurred";
            if (!File.Exists(blurBak)) {
                File.Copy(TilesPath, blurBak, false);
                Console.WriteLine("Kept blurred sheet: " + blurBak);
            }
        }

        const int SHEET_W = 512;
        int needH = FrameBottom(1539);
        using (var cleanBmp = LoadPngExact(clean))
        using (Bitmap tiles = ExpandExact(cleanBmp, SHEET_W, needH)) {
            Console.WriteLine("Base: " + clean + " -> " + tiles.Width + "x" + tiles.Height);

            // Classic / hardcoded
            StampStrip(tiles, "diamond.png", 16, 8);
            StampStrip(tiles, "diamond_eater.png", 41, 7); // Eater
            StampStrip(tiles, "granite_ore_melt.png", 36, 5); // idle granite + melt (replaces diamond_form)
            StampStrip(tiles, "protozo.png", 48, 8);
            StampStrip(tiles, "cillia.png", 56, 8);
            StampStrip(tiles, "aggress.png", 64, 8);
            StampStrip(tiles, "gull.png", 72, 8);
            StampStrip(tiles, "spinner.png", 226, 7);
            StampStrip(tiles, "boulder_eater.png", 233, 7);
            StampStrip(tiles, "tetrapus.png", 240, 7);
            StampStrip(tiles, "binocule.png", 247, 7);
            StampStrip(tiles, "creep.png", 254, 7);
            StampStrip(tiles, "sludg.png", 261, 7);
            StampStrip(tiles, "glutton.png", 268, 7);
            StampStrip(tiles, "hollow_diamond.png", 275, 8);
            StampStrip(tiles, "time_bomb.png", 283, 8);
            StampStrip(tiles, "pyram.png", 291, 7);
            StampStrip(tiles, "ruby.png", 298, 8);
            StampStrip(tiles, "magic_boulder.png", 306, 4);
            StampStrip(tiles, "sludg_saturated.png", 310, 7);

            // 3x3 sheets
            Stamp3x3(tiles, "puffer.png", 317, 18);
            Stamp3x3(tiles, "charger.png", 517, 1);
            StampFrame(tiles, "charger_icon.png", 0, 0, 526);
            Stamp3x3(tiles, "charger_blink.png", 527, 6);
            Stamp3x3(tiles, "charger_look_around.png", 581, 7);
            Stamp3x3(tiles, "charger_enrage.png", 644, 4);

            StampStrip(tiles, "blob.png", 479, 7);
            StampStrip(tiles, "portal.png", 486, 8);
            StampStrip(tiles, "mole.png", 494, 8);
            StampStrip(tiles, "fan.png", 502, 3);
            StampStrip(tiles, "angel.png", 510, 7);

            StampStrip(tiles, "well.png", 680, 8);
            StampStrip(tiles, "chum.png", 688, 8);
            StampStrip(tiles, "gallop_queen.png", 696, 8);
            StampStrip(tiles, "gallop_egg.png", 704, 8);
            StampStrip(tiles, "gallop_egg_pop.png", 712, 8);
            StampStrip(tiles, "gallop.png", 720, 8);

            StampStrip(tiles, "pegul_normo.png", 728, 8);
            StampStrip(tiles, "pegul_fatto.png", 736, 8);
            StampStrip(tiles, "pegul_tallo.png", 744, 8);
            StampStrip(tiles, "peful_bieye.png", 752, 8);
            StampStrip(tiles, "pegul_trieye.png", 760, 8);

            StampStrip(tiles, "fusion1.png", 768, 7);
            StampStrip(tiles, "fusion2.png", 776, 8);
            StampStrip(tiles, "fusion3.png", 784, 8);
            StampStrip(tiles, "fusion_4.png", 792, 8);

            StampStrip(tiles, "pegul_normo_fuse.png", 800, 8);
            StampStrip(tiles, "pegul_fatto_fuse.png", 808, 8);
            StampStrip(tiles, "pegul_tallo_fuse.png", 816, 8);
            StampStrip(tiles, "peful_bieye_fuse.png", 824, 8);
            StampStrip(tiles, "pegul_trieye_fuse.png", 832, 8);

            StampStrip(tiles, "fusion1_fuse.png", 840, 7);
            StampStrip(tiles, "fusion2_fuse.png", 848, 8);
            StampStrip(tiles, "fusion3_fuse.png", 856, 8);
            StampStrip(tiles, "fusion_4_fuse.png", 864, 8);
            StampStrip(tiles, "gate.png", 872, 4);
            StampStrip(tiles, "fusion1_teleport.png", 876, 7);
            StampStrip(tiles, "fusion3_damaged.png", 883, 8);

            StampStrip(tiles, "fusion5.png", 896, 8);
            StampStrip(tiles, "fusion5_fuse.png", 904, 8);
            StampStrip(tiles, "fusion5_aggro.png", 912, 8);
            StampStrip(tiles, "fusion5_become_aggro.png", 920, 8);

            StampStrip(tiles, "gallop_egg_fetus.png", 928, 1);
            StampStrip(tiles, "gallop_egg_develop.png", 929, 8);
            StampStrip(tiles, "sludg_become_sat.png", 937, 7);

            StampStrip(tiles, "chaos_idle.png", 944, 8);
            StampStrip(tiles, "chaos_craze.png", 952, 8);
            StampStrip(tiles, "chaos_become_craze.png", 960, 3);
            // CaveGullExplosion 963-966: no dedicated custom strip (skip)
            // ChaosExplosion 967-970: no dedicated custom strip (skip)

            StampFrame(tiles, "jimlin_ship_inactive.png", 0, 0, 971);
            StampStrip(tiles, "jimlin_ship.png", 972, 3);

            StampJimlin(tiles, "jimlin1", 975, 981, 989, 997, 1003, 1165);
            StampJimlin(tiles, "jimlin2", 1009, 1015, 1023, 1031, 1037, 1168);
            StampJimlin(tiles, "jimlin3", 1043, 1049, 1057, 1065, 1071, 1171);
            StampJimlin(tiles, "jimlin4", 1085, 1091, 1099, 1107, 1113, 1174);
            StampJimlin(tiles, "jimlin_king", 1119, 1125, 1133, 1141, 1147, 1177);

            StampStrip(tiles, "jimlin_block.png", 1077, 8);
            StampFrame(tiles, "jimlin_block_inactive.png", 0, 0, 1153);
            StampStrip(tiles, "private_gate.png", 1154, 4);
            StampStrip(tiles, "vault_button.png", 1158, 3);
            StampFrame(tiles, "king_ship_inactive.png", 0, 0, 1161);
            StampStrip(tiles, "king_ship_active.png", 1162, 3);

            StampStrip(tiles, "singularity.png", 1180, 4);
            StampStrip(tiles, "singularity_explode.png", 1184, 4);
            StampCosmic(tiles, "cosmic_ostia", 1188);
            StampCosmic(tiles, "cosmic_murus", 1204);
            StampCosmic(tiles, "cosmic_tera", 1220);
            StampCosmic(tiles, "cosmic_vitus", 1236);
            StampCosmic(tiles, "cosmic_adama", 1252);
            StampCosmic(tiles, "cosmic_terminus", 1268);
            StampCosmic(tiles, "cosmic_initia", 1284);
            StampCosmic(tiles, "cosmic_nihilus", 1300);

            StampFrame(tiles, "jimlin_dock.png", 0, 0, 1316);
            StampStrip(tiles, "magma.png", 1317, 16);
            StampStrip(tiles, "hot_boulder.png", 1333, 4);
            StampStrip(tiles, "hot_boulder_cracked.png", 1337, 4);
            StampStrip(tiles, "lava.png", 1341, 8);
            StampStrip(tiles, "fire.png", 1349, 2);
            StampStrip(tiles, "pyrozo.png", 1351, 8);
            StampStrip(tiles, "hellgull.png", 1359, 8);
            StampStrip(tiles, "charia.png", 1367, 8);
            StampStrip(tiles, "pyrozo_extinguished.png", 1376, 8);
            // PyrozoExplosion form strip (after Key 2020–2035; CoralBud owns 1996–2002).
            StampStrip(tiles, "pyrozo_form.png", 2036, 4);
            StampStrip(tiles, "gravel.png", 2040, 16);
            StampStrip(tiles, "obsidian_wall.png", 1384, 8);
            StampStrip(tiles, "obsidian_wall_cracked.png", 1392, 8);
            StampStrip(tiles, "worm.png", 1400, 8);
            StampFrame(tiles, "worm_body.png", 0, 0, 1408);
            StampStrip(tiles, "boulder_eater_become_hot.png", 1409, 3);
            StampStrip(tiles, "boulder_eater_hot.png", 1412, 8);
            StampStrip(tiles, "pyrope.png", 1424, 8); // Pyrobe
            StampStrip(tiles, "predator.png", 1432, 8);
            StampStrip(tiles, "predator_aggro.png", 1440, 8);
            StampStrip(tiles, "predator_turn_aggro.png", 1448, 4);
            StampStrip(tiles, "plankton.png", 1452, 8);
            StampStrip(tiles, "macow.png", 1460, 8);
            StampStrip(tiles, "macow_egg_hatch.png", 1468, 8);
            StampStrip(tiles, "moss.png", 1476, 16);
            StampStrip(tiles, "macow_egg_cooked.png", 1492, 8);
            StampStrip(tiles, "caterpillar.png", 1500, 8);
            StampStrip(tiles, "caterpillar_chrysalize.png", 1508, 8);
            StampStrip(tiles, "butterfly_release.png", 1516, 8);
            StampStrip(tiles, "butterfly.png", 1524, 8);
            StampStrip(tiles, "jelly.png", 1532, 8);
            StampStrip(tiles, "mossy_boulder.png", 1540, 4);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        // Replace original only after successful write (copy bytes, no GDI re-encode of dest)
        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        // Verify gate slot 872 matches gate.png frame 0 exactly
        VerifyExact("gate.png", 872);
        VerifyExact("private_gate.png", 1154);
        VerifyExact("protozo.png", 48);
        VerifyDirtAgainstClean(clean);
        Console.WriteLine("DONE");
    }

    static void StampRequestedOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(1539);
            if (tiles.Height < needH)
                throw new Exception("tiles too short; refuse expand. height=" + tiles.Height + " need=" + needH);

            StampStrip(tiles, "predator.png", 1432, 8);
            StampStrip(tiles, "predator_aggro.png", 1440, 8);
            StampStrip(tiles, "predator_turn_aggro.png", 1448, 4);
            StampStrip(tiles, "plankton.png", 1452, 8);
            StampStrip(tiles, "macow.png", 1460, 8);
            StampStrip(tiles, "macow_egg_hatch.png", 1468, 8);
            StampStrip(tiles, "moss.png", 1476, 16);
            StampStrip(tiles, "caterpillar.png", 1500, 8);
            StampStrip(tiles, "caterpillar_chrysalize.png", 1508, 8);
            StampStrip(tiles, "butterfly_release.png", 1516, 8);
            StampStrip(tiles, "butterfly.png", 1524, 8);
            StampStrip(tiles, "jelly.png", 1532, 8);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("predator.png", 1432);
        VerifyExact("predator_aggro.png", 1440);
        VerifyExact("predator_turn_aggro.png", 1448);
        VerifyExact("plankton.png", 1452);
        VerifyExact("macow.png", 1460);
        VerifyExact("macow_egg_hatch.png", 1468);
        VerifyExact("moss.png", 1476);
        VerifyExact("caterpillar.png", 1500);
        VerifyExact("caterpillar_chrysalize.png", 1508);
        VerifyExact("butterfly_release.png", 1516);
        VerifyExact("butterfly.png", 1524);
        VerifyExact("jelly.png", 1532);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampButterflyOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(1531);
            if (tiles.Height < needH)
                throw new Exception("tiles too short; refuse expand. height=" + tiles.Height + " need=" + needH);

            StampStrip(tiles, "hollow_diamond.png", 275, 8);
            StampStrip(tiles, "butterfly_release.png", 1516, 8);
            StampStrip(tiles, "butterfly.png", 1524, 8);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hollow_diamond.png", 275);
        VerifyExact("butterfly_release.png", 1516);
        VerifyExact("butterfly.png", 1524);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampJellyOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int jellyBase = 1532;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(jellyBase + 7);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "jelly.png", jellyBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("jelly.png", 108);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("jelly.png", jellyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampMossyBoulderOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int mossyBase = 1540;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(mossyBase + 3);
            if (tiles.Height < needH)
                throw new Exception("tiles too short; refuse expand. height=" + tiles.Height + " need=" + needH);

            StampStrip(tiles, "mossy_boulder.png", mossyBase, 4);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("mossy_boulder.png", 109);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("mossy_boulder.png", mossyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static int SHEET_W_CONST() { return 512; }

    static void StampMiniIconFromCustom(string file, int miniIndex) {
        string miniPath = Path.Combine(Root, "assets", "textures", "Editor", "mini_tiles.png");
        if (!File.Exists(miniPath)) throw new Exception("Missing " + miniPath);
        string srcPath = Path.Combine(Custom, file);
        if (!File.Exists(srcPath)) throw new Exception("Missing " + srcPath);

        const int miniW = 2;
        const int miniCols = 3;
        int col = miniIndex % miniCols;
        int row = miniIndex / miniCols;
        int needH = (row + 1) * miniW;

        using (var src = LoadPngExact(srcPath))
        using (Bitmap mini = LoadPngExact(miniPath)) {
            Bitmap work = mini;
            Bitmap expanded = null;
            if (mini.Height < needH || mini.Width < miniCols * miniW) {
                expanded = ExpandExact(mini, Math.Max(mini.Width, miniCols * miniW), Math.Max(mini.Height, needH));
                work = expanded;
                Console.WriteLine("Expanded mini_tiles to " + work.Width + "x" + work.Height);
            }

            // Average each 16x16 block of frame 0 into one mini pixel (2x2 icon).
            int dx = col * miniW;
            int dy = row * miniW;
            for (int py = 0; py < miniW; py++) {
                for (int px = 0; px < miniW; px++) {
                    long a = 0, r = 0, g = 0, b = 0, n = 0;
                    int x0 = px * 16, y0 = py * 16;
                    for (int y = y0; y < y0 + 16; y++) {
                        for (int x = x0; x < x0 + 16; x++) {
                            var c = src.GetPixel(x, y);
                            a += c.A; r += c.R; g += c.G; b += c.B;
                            n++;
                        }
                    }
                    work.SetPixel(dx + px, dy + py, Color.FromArgb(
                        (int)(a / n), (int)(r / n), (int)(g / n), (int)(b / n)));
                }
            }

            string outPath = miniPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            if (expanded != null) expanded.Dispose();
            File.Copy(outPath, miniPath, true);
            File.Delete(outPath);
            Console.WriteLine("Stamped mini icon " + file + " @" + miniIndex);
        }
    }

    static void StampMetamorphOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(1531);
            if (tiles.Height < needH)
                throw new Exception("tiles too short; refuse expand. height=" + tiles.Height + " need=" + needH);

            StampStrip(tiles, "caterpillar.png", 1500, 8);
            StampStrip(tiles, "caterpillar_chrysalize.png", 1508, 8);
            StampStrip(tiles, "butterfly_release.png", 1516, 8);
            StampStrip(tiles, "butterfly.png", 1524, 8);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("caterpillar.png", 1500);
        VerifyExact("caterpillar_chrysalize.png", 1508);
        VerifyExact("butterfly_release.png", 1516);
        VerifyExact("butterfly.png", 1524);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampGraniteMeltOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            StampStrip(tiles, "granite_ore_melt.png", 36, 5);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("granite_ore_melt.png", 36);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSpinnerOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            StampStrip(tiles, "spinner.png", 226, 7);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("spinner.png", 226);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHellgullOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int hellgullBase = 1359;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            StampStrip(tiles, "hellgull.png", hellgullBase, 8);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hellgull.png", hellgullBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampGrouperOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int grouperBase = 1593;
        const int alarmBase = 1601;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(alarmBase + 3);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "grouper.png", grouperBase, 8);
            StampStrip(work, "grouper_alarm.png", alarmBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("grouper.png", 114);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("grouper.png", grouperBase);
        VerifyExact("grouper_alarm.png", alarmBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampLandmineOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After hive nursery wall (1863); 1829 is a single gap before compressor.
        const int landmineBase = 1864;
        const int lastFrame = landmineBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "landmine.png", landmineBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("landmine.png", 116);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("landmine.png", landmineBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampGenomOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Layer order back->front; each variant is an 8-frame strip.
        const int bgBase = 1605;       // 1x8
        const int wingsBase = 1613;    // 3x8 -> 1613-1636
        const int legsBase = 1637;     // 4x8 -> 1637-1668
        const int spikesBase = 1669;   // 4x8 -> 1669-1700
        const int bodyBase = 1701;     // 5x8 -> 1701-1740
        const int eyesBase = 1741;     // 5x8 -> 1741-1780
        const int mouthBase = 1781;    // 4x8 -> 1781-1812
        const int eggBase = 1813;      // 1x8 hatch strip
        const int breedingBase = 1821; // 1x8 court particles
        const int compressorIdle = 1830; // 1x8
        const int compressorOpen = 1838; // 1x4
        const int landmineBase = 1864;   // 1x4 variants (after hive)
        const int lastFrame = landmineBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "genom_bg.png", bgBase, 8);
            StampStrip(work, "genom_wings1.png", wingsBase, 8);
            StampStrip(work, "genom_wings2.png", wingsBase + 8, 8);
            StampStrip(work, "genom_wings3.png", wingsBase + 16, 8);
            StampStrip(work, "genom_legs1.png", legsBase, 8);
            StampStrip(work, "genom_legs2.png", legsBase + 8, 8);
            StampStrip(work, "genom_legs3.png", legsBase + 16, 8);
            StampStrip(work, "genom_legs4.png", legsBase + 24, 8);
            StampStrip(work, "genom_spikes1.png", spikesBase, 8);
            StampStrip(work, "genom_spikes2.png", spikesBase + 8, 8);
            StampStrip(work, "genom_spikes3.png", spikesBase + 16, 8);
            StampStrip(work, "genom_spikes4.png", spikesBase + 24, 8);
            StampStrip(work, "genom_body1.png", bodyBase, 8);
            StampStrip(work, "genom_body2.png", bodyBase + 8, 8);
            StampStrip(work, "genom_body3.png", bodyBase + 16, 8);
            StampStrip(work, "genom_body4.png", bodyBase + 24, 8);
            StampStrip(work, "genom_body5.png", bodyBase + 32, 8);
            StampStrip(work, "genom_eyes1.png", eyesBase, 8);
            StampStrip(work, "genom_eyes2.png", eyesBase + 8, 8);
            StampStrip(work, "genom_eyes3.png", eyesBase + 16, 8);
            StampStrip(work, "genom_eyes4.png", eyesBase + 24, 8);
            StampStrip(work, "genom_eyes5.png", eyesBase + 32, 8);
            StampStrip(work, "genom_mouth1.png", mouthBase, 8);
            StampStrip(work, "genom_mouth2.png", mouthBase + 8, 8);
            StampStrip(work, "genom_mouth3.png", mouthBase + 16, 8);
            StampStrip(work, "genom_mouth4.png", mouthBase + 24, 8);
            StampStrip(work, "genom_egg.png", eggBase, 8);
            StampStrip(work, "genom_breeding.png", breedingBase, 8);
            StampStrip(work, "compressor.png", compressorIdle, 8);
            StampStrip(work, "compressor_open.png", compressorOpen, 4);
            StampStrip(work, "landmine.png", landmineBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("genom_body1.png", 115);
        StampMiniIconFromCustom("compressor.png", 117);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("genom_bg.png", bgBase);
        VerifyExact("genom_wings1.png", wingsBase);
        VerifyExact("genom_wings3.png", wingsBase + 16);
        VerifyExact("genom_legs1.png", legsBase);
        VerifyExact("genom_legs4.png", legsBase + 24);
        VerifyExact("genom_spikes1.png", spikesBase);
        VerifyExact("genom_spikes3.png", spikesBase + 16);
        VerifyExact("genom_spikes4.png", spikesBase + 24);
        VerifyExact("genom_body1.png", bodyBase);
        VerifyExact("genom_body4.png", bodyBase + 24);
        VerifyExact("genom_body5.png", bodyBase + 32);
        VerifyExact("genom_eyes1.png", eyesBase);
        VerifyExact("genom_eyes4.png", eyesBase + 24);
        VerifyExact("genom_eyes5.png", eyesBase + 32);
        VerifyExact("genom_mouth1.png", mouthBase);
        VerifyExact("genom_mouth4.png", mouthBase + 24);
        VerifyExact("genom_egg.png", eggBase);
        VerifyExact("genom_breeding.png", breedingBase);
        VerifyExact("compressor.png", compressorIdle);
        VerifyExact("compressor_open.png", compressorOpen);
        VerifyExact("landmine.png", landmineBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHiveWallsOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int matriarchWall = 1862;
        const int nurseryWall = 1863;
        const int storageWall = 1940;
        // After Parasite (2003–2010). Was 1945 — Water body owns that index.
        const int livingWall = 2011;
        const int lastFrame = livingWall;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampFrame(work, "hive_wall_matriarch.png", 0, 0, matriarchWall);
            StampFrame(work, "hive_wall_nursery.png", 0, 0, nurseryWall);
            StampFrame(work, "hive_wall_storage.png", 0, 0, storageWall);
            StampFrame(work, "hive_wall_living.png", 0, 0, livingWall);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("hive_wall_matriarch.png", 121);
        StampMiniIconFromCustom("hive_wall_nursery.png", 122);
        StampMiniIconFromCustom("hive_wall_storage.png", 129);
        StampMiniIconFromCustom("hive_wall_living.png", 130);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hive_wall_matriarch.png", matriarchWall);
        VerifyExact("hive_wall_nursery.png", nurseryWall);
        VerifyExact("hive_wall_storage.png", storageWall);
        VerifyExact("hive_wall_living.png", livingWall);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHiveHunterOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int storageWall = 1940;
        const int bubble = 1941;
        const int lastFrame = bubble + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampFrame(work, "hive_wall_storage.png", 0, 0, storageWall);
            StampStrip(work, "hive_hunter_bubble.png", bubble, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("hive_wall_storage.png", 129);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hive_wall_storage.png", storageWall);
        VerifyExact("hive_hunter_bubble.png", bubble);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampLockKeyOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After HiveLivingWall at 2011.
        const int lockBase = 2012;
        const int keyBase = 2020;
        const int lastFrame = keyBase + 15;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "lock.png", lockBase, 8);
            StampStrip(work, "key.png", keyBase, 16);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("lock.png", 135);
        StampMiniIconFromCustom("key.png", 136);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("lock.png", lockBase);
        VerifyExact("key.png", keyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampParasiteOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After CoralBud at 1996–2002.
        const int parasiteBase = 2003;
        const int lastFrame = parasiteBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "parasite.png", parasiteBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("parasite.png", 134);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("parasite.png", parasiteBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampCoralBudOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Coral at 1988–1995.
        const int budBase = 1996;
        const int lastFrame = budBase + 6;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "coral_bud.png", budBase, 7);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("coral_bud.png", budBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampCoralOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After water_explosion at 1984–1987.
        const int coralBase = 1988;
        const int lastFrame = coralBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "coral.png", coralBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("coral.png", 133);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("coral.png", coralBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampPrivateGateOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // PrivateGate owns 1154–1157 only. Do not touch Gate 872–875 or neighbors.
        const int privateBase = 1154;
        const int lastFrame = privateBase + 3;
        int dirtBefore;
        int gateProbeBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            // Probe regular Gate frame 0 so we can prove it stayed untouched.
            int gx = (872 % COLS) * TILE;
            int gy = (872 / COLS) * TILE;
            gateProbeBefore = tiles.GetPixel(gx, gy).ToArgb();
            int needH = FrameBottom(lastFrame);
            if (tiles.Height < needH)
                throw new Exception("tiles too short for private gate; refuse expand. height="
                    + tiles.Height + " need=" + needH);

            StampStrip(tiles, "private_gate.png", privateBase, 4);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("private_gate.png", 73);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("private_gate.png", privateBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
            int gx = (872 % COLS) * TILE;
            int gy = (872 / COLS) * TILE;
            if (tiles.GetPixel(gx, gy).ToArgb() != gateProbeBefore)
                throw new Exception("GATE FRAME 872 CHANGED - abort, wrong stamp region");
        }
        Console.WriteLine("VERIFY OK dirt + gate 872 untouched");
        Console.WriteLine("DONE");
    }

    static void StampGateOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int gateBase = 872;
        const int privateBase = 1154;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            StampStrip(tiles, "gate.png", gateBase, 4);
            StampStrip(tiles, "private_gate.png", privateBase, 4);

            string outPath = TilesPath + ".restamped.png";
            tiles.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("gate.png", 63);
        StampMiniIconFromCustom("private_gate.png", 73);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("gate.png", gateBase);
        VerifyExact("private_gate.png", privateBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampWaterOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int body = 1945;
        const int surface = 1946;
        const int lastFrame = surface + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampFrame(work, "water.png", 0, 0, body);
            StampStrip(work, "water_surface.png", surface, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("water_surface.png", 131);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("water.png", body);
        VerifyExact("water_surface.png", surface);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampWaterExplosionOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int waterBoom = 1984;
        const int lastFrame = waterBoom + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "water_explosion.png", waterBoom, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("water_explosion.png", waterBoom);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampPyrozoFormOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Key (2020–2035). CoralBud owns 1996–2002.
        const int formBase = 2036;
        const int lastFrame = formBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "pyrozo_form.png", formBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("pyrozo_form.png", formBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampQuasarOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After patrol (2172–2179): idle 2180–2187, attack 2188–2191, beam 2192–2195.
        const int idleBase = 2180;
        const int attackBase = 2188;
        const int beamBase = 2192;
        const int lastFrame = beamBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "quasar.png", idleBase, 8);
            StampStrip(work, "quasar_attack.png", attackBase, 4);
            StampStrip(work, "quasar_beam.png", beamBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("quasar.png", 149);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("quasar.png", idleBase);
        VerifyExact("quasar_attack.png", attackBase);
        VerifyExact("quasar_beam.png", beamBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampYetiOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Snow Boulder (2260–2263).
        const int yetiBase = 2264;
        const int lastFrame = yetiBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "yeti.png", yetiBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("yeti.png", 155);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("yeti.png", yetiBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSleeperOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Yeti (2264–2271).
        const int sleepBase = 2272;
        const int awakeBase = 2276;
        const int lastFrame = awakeBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "sleeper_sleep.png", sleepBase, 4);
            StampStrip(work, "sleeper.png", awakeBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("sleeper_sleep.png", 156);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("sleeper_sleep.png", sleepBase);
        VerifyExact("sleeper.png", awakeBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSnowStormOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Sleeper awake (2276–2283).
        const int snowStormBase = 2284;
        const int lastFrame = snowStormBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "snowstorm.png", snowStormBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("snowstorm.png", 157);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("snowstorm.png", snowStormBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampNebulaOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Snow Storm (2284–2291).
        const int nebulaBase = 2292;
        const int lastFrame = nebulaBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "nebula.png", nebulaBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("nebula.png", 158);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("nebula.png", nebulaBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampNebulaRegenOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Nebula (2292–2299).
        const int regenBase = 2300;
        const int lastFrame = regenBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "nebula_regenerate.png", regenBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("nebula_regenerate.png", regenBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampFunnelOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Funnel 2335–2342 (8f); FunnelCrazed 2343–2350 (8f);
        // become morph 2351–2352 (2f). After Soul idle 2327–2334.
        const int funnelBase = 2335;
        const int funnelCount = 8;
        const int crazedBase = 2343;
        const int crazedCount = 8;
        const int becomeBase = 2351;
        const int becomeCount = 2;
        const int lastFrame = becomeBase + becomeCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "funnel.png", funnelBase, funnelCount);
            StampStrip(work, "funnel_crazed.png", crazedBase, crazedCount);
            StampStrip(work, "funnel_become_crazed.png", becomeBase, becomeCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("funnel.png", 161);
        StampMiniIconFromCustom("funnel_crazed.png", 162);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("funnel.png", funnelBase);
        VerifyExact("funnel_crazed.png", crazedBase);
        VerifyExact("funnel_become_crazed.png", becomeBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampMesmerOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Mesmer idle 2353–2360 (8f); teleport 2361–2364 (4f). After Funnel become 2351–2352.
        const int idleBase = 2353;
        const int idleCount = 8;
        const int teleportBase = 2361;
        const int teleportCount = 4;
        const int lastFrame = teleportBase + teleportCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "mesmer.png", idleBase, idleCount);
            StampStrip(work, "mesmer_teleport.png", teleportBase, teleportCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("mesmer.png", 163);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("mesmer.png", idleBase);
        VerifyExact("mesmer_teleport.png", teleportBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampZohalOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Zohal idle 2365–2372 (8f). After Mesmer teleport 2361–2364.
        const int idleBase = 2365;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "zohal.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("zohal.png", 164);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("zohal.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampRadiozoOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Radiozo idle 2400–2407 (8f). After SoulBullet 2392–2399.
        const int idleBase = 2400;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "radiozo.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("radiozo.png", 167);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("radiozo.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHeavenGullOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Heaven Gull idle 2408–2415 (8f); teleport 2416–2419 (4f). After Radiozo 2400–2407.
        const int idleBase = 2408;
        const int idleCount = 8;
        const int teleportBase = 2416;
        const int teleportCount = 4;
        const int lastFrame = teleportBase + teleportCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "heavengull.png", idleBase, idleCount);
            StampStrip(work, "heavengull_teleport.png", teleportBase, teleportCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("heavengull.png", 168);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("heavengull.png", idleBase);
        VerifyExact("heavengull_teleport.png", teleportBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHydranOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Hydran idle 2420–2427 (8f). After Heaven Gull teleport 2416–2419.
        const int idleBase = 2420;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "hydran.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("hydran.png", 169);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hydran.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampShaleOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Shale variants 2428–2435 (8f). After Hydran 2420–2427.
        const int idleBase = 2428;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "shale.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("shale.png", 170);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("shale.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampBuoyaOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Buoya idle 2436–2443 (8f). After Shale 2428–2435.
        const int idleBase = 2436;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "buoya.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("buoya.png", 171);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("buoya.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampPetOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Pet idle 2444–2451 (8f). After Buoya 2436–2443.
        const int idleBase = 2444;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "pet.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("pet.png", 172);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("pet.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampStoneOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Stone variants 2452–2459 (8f). After Pet 2444–2451.
        const int idleBase = 2452;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "stone.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("stone.png", 173);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("stone.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampFlipflopOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Flipflop 2460–2463 (4f). After Stone 2452–2459.
        const int idleBase = 2460;
        const int idleCount = 4;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "flipflop.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("flipflop.png", 174);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("flipflop.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampQuestoOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Questo idle 2464–2466 (3f), aaa 2467–2470 (4f). After Flipflop 2460–2463.
        const int idleBase = 2464;
        const int idleCount = 3;
        const int aaaBase = 2467;
        const int aaaCount = 10;
        const int lastFrame = aaaBase + aaaCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "questo.png", idleBase, idleCount);
            StampStrip(work, "questo_aaa.png", aaaBase, aaaCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("questo.png", 175);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("questo.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSingerOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Door 2477–2484, idle 2485–2492, sing 2493–2500,
        // listen 2501–2504, wrong 2505–2508, correct 2509–2512, idle-correct 2513–2520,
        // block notes 2521–2568 (4 frames each).
        const int doorBase = 2477;
        const int idleBase = 2485;
        const int singBase = 2493;
        const int listenBase = 2501;
        const int wrongBase = 2505;
        const int correctBase = 2509;
        const int idleOkBase = 2513;
        const int blockBase = 2521;
        const int lastFrame = blockBase + 12 * 4 - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "singer_door.png", doorBase, 8);
            StampStrip(work, "singer_idle.png", idleBase, 8);
            StampStrip(work, "singer_sing.png", singBase, 8);
            StampStrip(work, "singer_listen.png", listenBase, 4);
            StampStrip(work, "singer_wrong.png", wrongBase, 4);
            StampStrip(work, "singer_correct.png", correctBase, 4);
            StampStrip(work, "singer_idle_correct.png", idleOkBase, 8);
            for (int note = 0; note < 12; note++)
                StampStrip(work, "singer_block" + (note + 1) + ".png", blockBase + note * 4, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("singer_door.png", 176);
        StampMiniIconFromCustom("singer_idle.png", 177);
        StampMiniIconFromCustom("singer_block1.png", 178);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("singer_door.png", doorBase);
        VerifyExact("singer_idle.png", idleBase);
        VerifyExact("singer_sing.png", singBase);
        VerifyExact("singer_listen.png", listenBase);
        VerifyExact("singer_wrong.png", wrongBase);
        VerifyExact("singer_correct.png", correctBase);
        VerifyExact("singer_idle_correct.png", idleOkBase);
        VerifyExact("singer_block1.png", blockBase);
        VerifyExact("singer_block12.png", blockBase + 11 * 4);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSoulOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Form 2317–2326 (10f); idle 2327–2334 (8f). After elixir surface 2309–2316.
        const int formBase = 2317;
        const int formCount = 10;
        const int idleBase = 2327;
        const int idleCount = 8;
        const int lastFrame = idleBase + idleCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "soul_form.png", formBase, formCount);
            StampStrip(work, "soul.png", idleBase, idleCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("soul.png", 160);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("soul_form.png", formBase);
        VerifyExact("soul.png", idleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampElixirOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // Body at 2308; surface strip at 2309–2316 (after NebulaRegen 2300–2307).
        const int elixirBase = 2308;
        const int surfaceBase = 2309;
        const int surfaceCount = 8;
        const int lastFrame = surfaceBase + surfaceCount - 1;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "elixir.png", elixirBase, 1);
            StampStrip(work, "elixir_surface.png", surfaceBase, surfaceCount);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("elixir.png", 159);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("elixir.png", elixirBase);
        VerifyExact("elixir_surface.png", surfaceBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSnowBoulderOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Snow (2244–2259).
        const int snowBoulderBase = 2260;
        const int lastFrame = snowBoulderBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "snow_boulder.png", snowBoulderBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("snow_boulder.png", 154);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("snow_boulder.png", snowBoulderBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSnowOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Shelled bare (2236–2243).
        const int snowBase = 2244;
        const int lastFrame = snowBase + 15;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "snow.png", snowBase, 16);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("snow.png", 153);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("snow.png", snowBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampShelledOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Viro infest (2220–2223): body 2224–2231, sleep 2232–2235, bare 2236–2243.
        const int bodyBase = 2224;
        const int sleepBase = 2232;
        const int bareBase = 2236;
        const int lastFrame = bareBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "shelled.png", bodyBase, 8);
            StampStrip(work, "shelled_sleep.png", sleepBase, 4);
            StampStrip(work, "shelled_bare.png", bareBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("shelled.png", 152);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("shelled.png", bodyBase);
        VerifyExact("shelled_sleep.png", sleepBase);
        VerifyExact("shelled_bare.png", bareBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampViroOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Sentinel bubble (2204–2207): body 2208–2215, form 2216–2219, infest 2220–2223.
        const int bodyBase = 2208;
        const int formBase = 2216;
        const int infestBase = 2220;
        const int lastFrame = infestBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "viro.png", bodyBase, 8);
            StampStrip(work, "viro_form.png", formBase, 4);
            StampStrip(work, "viro_infest.png", infestBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("viro.png", 151);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("viro.png", bodyBase);
        VerifyExact("viro_form.png", formBase);
        VerifyExact("viro_infest.png", infestBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSentinelOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Quasar (2180–2195): body 2196–2203, bubble 2204–2207.
        const int bodyBase = 2196;
        const int bubbleBase = 2204;
        const int lastFrame = bubbleBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "sentinal.png", bodyBase, 8);
            StampStrip(work, "sentinal_bubble.png", bubbleBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("sentinal.png", 150);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("sentinal.png", bodyBase);
        VerifyExact("sentinal_bubble.png", bubbleBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampPatrolOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After buildit (2164–2171).
        const int bodyBase = 2172;
        const int lastFrame = bodyBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "patrol.png", bodyBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("patrol.png", 148);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("patrol.png", bodyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampBuilditOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After squipus (2156–2163).
        const int bodyBase = 2164;
        const int lastFrame = bodyBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "buildit.png", bodyBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("buildit.png", 147);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("buildit.png", bodyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampSquipusOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After puppeteer overlay (2152–2155).
        const int bodyBase = 2156;
        const int lastFrame = bodyBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "squipus.png", bodyBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("squipus.png", 146);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("squipus.png", bodyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampPuppeteerOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After plant_explosion (2140–2143).
        const int bodyBase = 2144;
        const int overlayBase = 2152;
        const int lastFrame = overlayBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "puppeteer.png", bodyBase, 8);
            StampStrip(work, "puppeteer_overlay.png", overlayBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("puppeteer.png", 145);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("puppeteer.png", bodyBase);
        VerifyExact("puppeteer_overlay.png", overlayBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampPlantExplosionOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After rose_fly (2132–2139).
        const int plantBase = 2140;
        const int lastFrame = plantBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "plant_explosion.png", plantBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("plant_explosion.png", plantBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampRoseOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After Agent (2088–2099).
        const int growUp = 2100;
        const int growRight = 2108;
        const int growLeft = 2116;
        const int growDown = 2124;
        const int flyBase = 2132;
        const int lastFrame = flyBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "rose_grow.png", growUp, 8);
            StampStripRotated(work, "rose_grow.png", growRight, 8, RotateFlipType.Rotate90FlipNone);
            StampStripRotated(work, "rose_grow.png", growLeft, 8, RotateFlipType.Rotate270FlipNone);
            StampStripRotated(work, "rose_grow.png", growDown, 8, RotateFlipType.Rotate180FlipNone);
            StampStrip(work, "rose_fly.png", flyBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("rose_grow.png", 143);
        StampMiniIconFromCustom("rose_fly.png", 144);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("rose_grow.png", growUp);
        VerifyExact("rose_fly.png", flyBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampAgentOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After lapis (2080–2087).
        const int agentBase = 2088;
        const int watchBase = 2096;
        const int lastFrame = watchBase + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "agent.png", agentBase, 8);
            StampStrip(work, "agent_watch.png", watchBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("agent.png", 142);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("agent.png", agentBase);
        VerifyExact("agent_watch.png", watchBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampLapisOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After emerald (2072–2079).
        const int lapisBase = 2080;
        const int lastFrame = lapisBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "lapis.png", lapisBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("lapis.png", 141);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("lapis.png", lapisBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampBonusGemsOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After gravel (2040–2055).
        const int spinelBase = 2056;
        const int hourglassBase = 2064;
        const int emeraldBase = 2072;
        const int lastFrame = emeraldBase + 7;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "life.png", spinelBase, 8);
            StampStrip(work, "time.png", hourglassBase, 8);
            StampStrip(work, "check_point.png", emeraldBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("life.png", 138);
        StampMiniIconFromCustom("time.png", 139);
        StampMiniIconFromCustom("check_point.png", 140);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("life.png", spinelBase);
        VerifyExact("time.png", hourglassBase);
        VerifyExact("check_point.png", emeraldBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampGravelOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        // After pyrozo_form (2036–2039).
        const int gravelBase = 2040;
        const int lastFrame = gravelBase + 15;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "gravel.png", gravelBase, 16);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("gravel.png", 137);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("gravel.png", gravelBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampFishOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int moveR = 1954;
        const int moveL = 1962;
        const int turnL = 1970;
        const int turnR = 1977;
        const int lastFrame = turnR + 6;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "fish_move_right.png", moveR, 8);
            StampStripFlipped(work, "fish_move_right.png", moveL, 8);
            StampStrip(work, "fish_turn_left.png", turnL, 7);
            StampStripFlipped(work, "fish_turn_left.png", turnR, 7);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("fish_move_right.png", 132);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("fish_move_right.png", moveR);
        VerifyExact("fish_turn_left.png", turnL);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHiveJobsOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int servant = 1868;
        const int collector = 1876;
        const int hunter = 1884;
        const int builder = 1892;
        const int guard = 1900;
        const int digger = 1908;
        const int turnServant = 1916;
        const int turnCollector = 1920;
        const int turnHunter = 1924;
        const int turnBuilder = 1928;
        const int turnGuard = 1932;
        const int turnDigger = 1936;
        const int lastFrame = turnDigger + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "hive_servant.png", servant, 8);
            StampStrip(work, "hive_collector.png", collector, 8);
            StampStrip(work, "hive_hunter.png", hunter, 8);
            StampStrip(work, "hive_builder.png", builder, 8);
            StampStrip(work, "hive_guard.png", guard, 8);
            StampStrip(work, "hive_digger.png", digger, 8);
            StampStrip(work, "hive_turn_servant.png", turnServant, 4);
            StampStrip(work, "hive_turn_collector.png", turnCollector, 4);
            StampStrip(work, "hive_turn_hunter.png", turnHunter, 4);
            StampStrip(work, "hive_turn_builder.png", turnBuilder, 4);
            StampStrip(work, "hive_turn_guard.png", turnGuard, 4);
            StampStrip(work, "hive_turn_digger.png", turnDigger, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("hive_servant.png", 123);
        StampMiniIconFromCustom("hive_collector.png", 124);
        StampMiniIconFromCustom("hive_hunter.png", 125);
        StampMiniIconFromCustom("hive_builder.png", 126);
        StampMiniIconFromCustom("hive_guard.png", 127);
        StampMiniIconFromCustom("hive_digger.png", 128);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hive_servant.png", servant);
        VerifyExact("hive_digger.png", digger);
        VerifyExact("hive_turn_servant.png", turnServant);
        VerifyExact("hive_turn_digger.png", turnDigger);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampHiveOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int matriarch = 1842;
        const int larva = 1850;
        const int hiveWall = 1858;
        const int matriarchWall = 1862;
        const int nurseryWall = 1863;
        const int lastFrame = nurseryWall;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "hive_matriarch.png", matriarch, 8);
            StampStrip(work, "hive_larva.png", larva, 8);
            StampStrip(work, "hive_wall.png", hiveWall, 4);
            StampFrame(work, "hive_wall_matriarch.png", 0, 0, matriarchWall);
            StampFrame(work, "hive_wall_nursery.png", 0, 0, nurseryWall);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("hive_matriarch.png", 118);
        StampMiniIconFromCustom("hive_larva.png", 119);
        StampMiniIconFromCustom("hive_wall.png", 120);
        StampMiniIconFromCustom("hive_wall_matriarch.png", 121);
        StampMiniIconFromCustom("hive_wall_nursery.png", 122);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("hive_matriarch.png", matriarch);
        VerifyExact("hive_larva.png", larva);
        VerifyExact("hive_wall.png", hiveWall);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampCompressorOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int compressorIdle = 1830;
        const int compressorOpen = 1838;
        const int lastFrame = compressorOpen + 3;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(lastFrame);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "compressor.png", compressorIdle, 8);
            StampStrip(work, "compressor_open.png", compressorOpen, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("compressor.png", 117);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("compressor.png", compressorIdle);
        VerifyExact("compressor_open.png", compressorOpen);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampShadeOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int shadeBase = 1577;
        const int disappearBase = 1585;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(disappearBase + 7);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "shade.png", shadeBase, 8);
            StampStrip(work, "shade_disappear.png", disappearBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("shade.png", 113);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("shade.png", shadeBase);
        VerifyExact("shade_disappear.png", disappearBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampMimicOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int mimicBase = 1561;
        const int turnBase = 1569;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(turnBase + 7);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "mimic.png", mimicBase, 8);
            StampStrip(work, "mimic_turn.png", turnBase, 8);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("mimic.png", 112);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("mimic.png", mimicBase);
        VerifyExact("mimic_turn.png", turnBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampTrapOpenOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int openBase = 1557;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(openBase + 3);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "trap_open.png", openBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);
        VerifyExact("trap_open.png", openBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampTrapOntoCurrent() {
        if (!File.Exists(TilesPath)) throw new Exception("Missing " + TilesPath);
        const int emptyFrame = 1544;
        const int fillingBase = 1545;
        const int fullBase = 1553;
        const int openBase = 1557;
        int dirtBefore;
        using (Bitmap tiles = LoadPngExact(TilesPath)) {
            dirtBefore = tiles.GetPixel(0, 0).ToArgb();
            int needH = FrameBottom(openBase + 3);
            Bitmap work = tiles;
            Bitmap expanded = null;
            if (tiles.Height < needH) {
                expanded = ExpandExact(tiles, SHEET_W_CONST(), needH);
                work = expanded;
                Console.WriteLine("Expanded tiles to " + work.Width + "x" + work.Height);
            }

            StampStrip(work, "trap_empty.png", emptyFrame, 1);
            StampStrip(work, "trap_filling.png", fillingBase, 8);
            StampStrip(work, "trap_full.png", fullBase, 1);
            StampStrip(work, "trap_open.png", openBase, 4);

            string outPath = TilesPath + ".restamped.png";
            work.Save(outPath, ImageFormat.Png);
            Console.WriteLine("Wrote " + outPath);
            if (expanded != null) expanded.Dispose();
        }

        File.Copy(TilesPath + ".restamped.png", TilesPath, true);
        File.Delete(TilesPath + ".restamped.png");
        Console.WriteLine("Replaced " + TilesPath);

        StampMiniIconFromCustom("trap_empty.png", 110);
        StampMiniIconFromCustom("trap_full.png", 111);

        Console.WriteLine("Stamped=" + stamped + " skipped=" + skipped);
        foreach (var line in log) Console.WriteLine(line);

        VerifyExact("trap_empty.png", emptyFrame);
        VerifyExact("trap_filling.png", fillingBase);
        VerifyExact("trap_full.png", fullBase);
        VerifyExact("trap_open.png", openBase);
        using (var tiles = LoadPngExact(TilesPath)) {
            if (tiles.GetPixel(0, 0).ToArgb() != dirtBefore)
                throw new Exception("DIRT PIXEL CHANGED - abort, sheet was re-encoded badly");
        }
        Console.WriteLine("VERIFY OK dirt untouched");
        Console.WriteLine("DONE");
    }

    static void StampJimlin(Bitmap tiles, string prefix, int idle, int moveR, int moveL, int pushR, int pushL, int blink) {
        StampStrip(tiles, prefix + "_idle.png", idle, 6);
        StampStrip(tiles, prefix + "_move_right.png", moveR, 8);
        StampStripFlipped(tiles, prefix + "_move_right.png", moveL, 8);
        StampStrip(tiles, prefix + "_push_right.png", pushR, 6);
        StampStripFlipped(tiles, prefix + "_push_right.png", pushL, 6);
        StampStrip(tiles, prefix + "_blink.png", blink, 3);
    }

    static void StampCosmic(Bitmap tiles, string prefix, int idleBase) {
        StampStrip(tiles, prefix + ".png", idleBase, 8);
        StampStrip(tiles, prefix + "_form.png", idleBase + 8, 8);
    }

    static void StampStrip(Bitmap tiles, string file, int frameBase, int maxFrames) {
        string path = Path.Combine(Custom, file);
        if (!File.Exists(path)) { Skip(file, "missing"); return; }
        using (var src = Load(path)) {
            if (src.Width < TILE) { Skip(file, "width"); return; }
            int frames = Math.Min(maxFrames, src.Height / TILE);
            for (int i = 0; i < frames; i++)
                Blit(tiles, src, 0, i * TILE, TILE, TILE, FrameX(frameBase + i), FrameY(frameBase + i), false);
            Ok(file, frameBase, frames);
        }
    }

    static void StampStripRotated(Bitmap tiles, string file, int frameBase, int maxFrames, RotateFlipType rot) {
        string path = Path.Combine(Custom, file);
        if (!File.Exists(path)) { Skip(file, "missing-rot"); return; }
        using (var src = Load(path)) {
            if (src.Width < TILE) { Skip(file, "width-rot"); return; }
            int frames = Math.Min(maxFrames, src.Height / TILE);
            for (int i = 0; i < frames; i++) {
                using (var frame = new Bitmap(TILE, TILE, PixelFormat.Format32bppArgb)) {
                    using (var g = Graphics.FromImage(frame)) {
                        g.CompositingMode = System.Drawing.Drawing2D.CompositingMode.SourceCopy;
                        g.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.NearestNeighbor;
                        g.PixelOffsetMode = System.Drawing.Drawing2D.PixelOffsetMode.Half;
                        g.DrawImage(src,
                            new Rectangle(0, 0, TILE, TILE),
                            new Rectangle(0, i * TILE, TILE, TILE),
                            GraphicsUnit.Pixel);
                    }
                    frame.RotateFlip(rot);
                    Blit(tiles, frame, 0, 0, TILE, TILE, FrameX(frameBase + i), FrameY(frameBase + i), false);
                }
            }
            Ok(file + " [" + rot + "]", frameBase, frames);
        }
    }

    static void StampStripFlipped(Bitmap tiles, string file, int frameBase, int maxFrames) {
        string path = Path.Combine(Custom, file);
        if (!File.Exists(path)) { Skip(file, "missing-flip"); return; }
        using (var src = Load(path)) {
            int frames = Math.Min(maxFrames, src.Height / TILE);
            for (int i = 0; i < frames; i++)
                Blit(tiles, src, 0, i * TILE, TILE, TILE, FrameX(frameBase + i), FrameY(frameBase + i), true);
            Ok(file + " [flip]", frameBase, frames);
        }
    }

    static void StampFrame(Bitmap tiles, string file, int sx, int sy, int frame) {
        string path = Path.Combine(Custom, file);
        if (!File.Exists(path)) { Skip(file, "missing"); return; }
        using (var src = Load(path)) {
            Blit(tiles, src, sx, sy, TILE, TILE, FrameX(frame), FrameY(frame), false);
            Ok(file, frame, 1);
        }
    }

    static void Stamp3x3(Bitmap tiles, string file, int frameBase, int maxFrames) {
        string path = Path.Combine(Custom, file);
        if (!File.Exists(path)) { Skip(file, "missing"); return; }
        using (var src = Load(path)) {
            if (src.Width < 96) { Skip(file, "not 96 wide"); return; }
            int frames = Math.Min(maxFrames, src.Height / 96);
            for (int f = 0; f < frames; f++) {
                for (int slot = 0; slot < 9; slot++) {
                    int sx = (slot % 3) * TILE;
                    int sy = f * 96 + (slot / 3) * TILE;
                    int frame = frameBase + f * 9 + slot;
                    Blit(tiles, src, sx, sy, TILE, TILE, FrameX(frame), FrameY(frame), false);
                }
            }
            Ok(file + " [3x3]", frameBase, frames);
        }
    }

    static void Blit(Bitmap dst, Bitmap src, int sx, int sy, int w, int h, int dx, int dy, bool flipX) {
        if (dx < 0 || dy < 0 || dx + w > dst.Width || dy + h > dst.Height)
            throw new Exception("dest OOB " + dx + "," + dy);
        if (sx < 0 || sy < 0 || sx + w > src.Width || sy + h > src.Height)
            throw new Exception("src OOB " + sx + "," + sy);

        var srcRect = new Rectangle(sx, sy, w, h);
        var dstRect = new Rectangle(dx, dy, w, h);
        var srcData = src.LockBits(srcRect, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        var dstData = dst.LockBits(dstRect, ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        try {
            int srcStride = srcData.Stride;
            int dstStride = dstData.Stride;
            byte[] row = new byte[w * 4];
            for (int y = 0; y < h; y++) {
                IntPtr srcRow = srcData.Scan0 + y * srcStride;
                Marshal.Copy(srcRow, row, 0, row.Length);
                if (flipX) {
                    for (int x = 0; x < w / 2; x++) {
                        int a = x * 4;
                        int b = (w - 1 - x) * 4;
                        for (int k = 0; k < 4; k++) {
                            byte t = row[a + k];
                            row[a + k] = row[b + k];
                            row[b + k] = t;
                        }
                    }
                }
                IntPtr dstRow = dstData.Scan0 + y * dstStride;
                Marshal.Copy(row, 0, dstRow, row.Length);
            }
        } finally {
            src.UnlockBits(srcData);
            dst.UnlockBits(dstData);
        }
        stamped++;
    }

    static Bitmap Load(string path) { return LoadPngExact(path); }

    static Bitmap LoadPngExact(string path) {
        using (var ms = new MemoryStream(File.ReadAllBytes(path)))
        using (var img = Image.FromStream(ms, false, false)) {
            var dst = new Bitmap(img.Width, img.Height, PixelFormat.Format32bppArgb);
            var srcBmp = img as Bitmap;
            if (srcBmp != null && srcBmp.PixelFormat == PixelFormat.Format32bppArgb) {
                CopyRect(srcBmp, 0, 0, dst, 0, 0, img.Width, img.Height);
            } else {
                for (int y = 0; y < img.Height; y++)
                    for (int x = 0; x < img.Width; x++)
                        dst.SetPixel(x, y, srcBmp != null ? srcBmp.GetPixel(x, y) : ((Bitmap)img).GetPixel(x, y));
            }
            return dst;
        }
    }

    static Bitmap ExpandExact(Bitmap src, int newW, int newH) {
        if (src.Width > newW || src.Height > newH)
            throw new Exception("refuse shrink/crop: " + src.Width + "x" + src.Height + " -> " + newW + "x" + newH);
        var dst = new Bitmap(newW, newH, PixelFormat.Format32bppArgb);
        var data = dst.LockBits(new Rectangle(0, 0, newW, newH), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        try {
            int bytes = Math.Abs(data.Stride) * newH;
            Marshal.Copy(new byte[bytes], 0, data.Scan0, bytes);
        } finally {
            dst.UnlockBits(data);
        }
        CopyRect(src, 0, 0, dst, 0, 0, src.Width, src.Height);
        return dst;
    }

    static void CopyRect(Bitmap src, int sx, int sy, Bitmap dst, int dx, int dy, int w, int h) {
        Blit(dst, src, sx, sy, w, h, dx, dy, false);
        stamped--; // CopyRect is not a sprite stamp
    }

    static int FrameX(int frame) { return (frame % COLS) * TILE; }
    static int FrameY(int frame) { return (frame / COLS) * TILE; }
    static int FrameBottom(int frame) { return FrameY(frame) + TILE; }

    static void Ok(string file, int frameBase, int frames) {
        log.Add("OK " + file + " -> " + frameBase + " x" + frames);
    }
    static void Skip(string file, string why) {
        skipped++;
        log.Add("SKIP " + file + " (" + why + ")");
    }

    static void VerifyExact(string file, int frame) {
        string path = Path.Combine(Custom, file);
        using (var src = Load(path))
        using (var tiles = new Bitmap(new MemoryStream(File.ReadAllBytes(TilesPath)))) {
            for (int y = 0; y < TILE; y++)
                for (int x = 0; x < TILE; x++) {
                    var a = src.GetPixel(x, y);
                    var b = tiles.GetPixel(FrameX(frame) + x, FrameY(frame) + y);
                    if (a.ToArgb() != b.ToArgb())
                        throw new Exception("VERIFY FAIL " + file + " frame " + frame + " at " + x + "," + y);
                }
        }
        Console.WriteLine("VERIFY OK " + file + " @" + frame);
    }

    static void VerifyDirtAgainstClean(string cleanPath) {
        using (var clean = LoadPngExact(cleanPath))
        using (var tiles = LoadPngExact(TilesPath)) {
            for (int y = 0; y < TILE; y++)
                for (int x = 0; x < TILE; x++) {
                    if (clean.GetPixel(x, y).ToArgb() != tiles.GetPixel(x, y).ToArgb())
                        throw new Exception("DIRT MISMATCH at " + x + "," + y + " classic tiles were altered");
                }
        }
        Console.WriteLine("VERIFY OK dirt frame 0 matches GitHub clean sheet");
    }
}
