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
		private NamedPipeServerStream? pipeServer;
		private StreamReader? pipeReader;
		private StreamWriter? pipeWriter;

		public override void Load()
		{
			// create pipe server
			pipeServer = new NamedPipeServerStream(
				"terraria-chaos-mod", 
				PipeDirection.InOut, 
				1, 
				PipeTransmissionMode.Byte, 
				PipeOptions.Asynchronous
			);

			// wait for the client to connect
			ModContent.GetInstance<terrariachaosmod>().Logger.Info("Waiting for chaos mod client connection.");
			pipeServer.WaitForConnection();
			ModContent.GetInstance<terrariachaosmod>().Logger.Info("Chaos mod client connected.");

			// create a reader for the pipe
			// the client will control the events so a writer isn't needed
			pipeReader = new StreamReader(pipeServer, Encoding.UTF8);

			// get the connect message from the client
			string? connectMsg = pipeReader.ReadLine();
			if (connectMsg == null)
			{
				ModContent.GetInstance<terrariachaosmod>().Logger.Error("Failed to receive connection message from client.");
				Unload();
			}

			ModContent.GetInstance<terrariachaosmod>().Logger.Info("Received connection message from client: " + connectMsg);
		}

		public override void Unload()
		{
			pipeServer.Close();
		}
	}
}
