using Terraria;
using Terraria.ModLoader;

namespace terrariachaosmod
{
    public class ModSystemHooks : ModSystem
    {
        public static PipeCommunication pipe = new();

        public override void PostUpdateEverything()
        {
            // read messages from the client
            while (pipe.messages.TryDequeue(out string? msg))
            {
                // just print the message for now
                ModContent.GetInstance<terrariachaosmod>().Logger.Info("Message received: " + msg);
            }
        }
    }
}