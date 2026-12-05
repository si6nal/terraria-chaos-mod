using Terraria;
using Terraria.ModLoader;

namespace terrariachaosmod
{
    public class Game : ModSystem
    {
        public override void PostUpdateEverything()
        {
            // get the local player
            Player player = Main.LocalPlayer;

            // make sure the player is active and not dead so events can be applied
            if (!player.active || player.dead)
            {
                // ignore tick
                return;
            }

            // make the player immune, this is temporary just poc that this works
            player.immune = true;
            player.immuneTime = 2;
            ModContent.GetInstance<terrariachaosmod>().Logger.Info("immune");
        }
    }
}