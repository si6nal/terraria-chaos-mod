using Terraria;
using Terraria.ModLoader;

namespace terrariachaosmod
{
    public class ModSystemHooks : ModSystem
    {
        public static PipeCommunication pipe = new();

        public override void PostUpdateEverything()
        {
            while (pipe.messages.TryDequeue(out string? msg))
            {
                ModContent.GetInstance<terrariachaosmod>().Logger.Info("Message received: " + msg);
            }
        }
    }
}