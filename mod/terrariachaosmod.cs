using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Pipes;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using Terraria.ModLoader;

namespace terrariachaosmod
{
	// Please read https://github.com/tModLoader/tModLoader/wiki/Basic-tModLoader-Modding-Guide#mod-skeleton-contents for more information about the various files in a mod.
	public class terrariachaosmod : Mod
	{
		public override void Load()
		{
			// start pipe server
			_ = StartPipeServer();
		}

		public override void Unload()
		{
			// clean up pipe server
			ModSystemHooks.pipe.Close();
		}

		private async Task StartPipeServer()
		{
			try
			{
				// start pipe server
				await ModSystemHooks.pipe.StartPipeServer();
				ModContent.GetInstance<terrariachaosmod>().Logger.Error("Client disconnected (Task).");
			}
			catch (Exception e)
			{
				ModContent.GetInstance<terrariachaosmod>().Logger.Error("Pipe exception: " + e.Message);
			}
		}
	}
}
