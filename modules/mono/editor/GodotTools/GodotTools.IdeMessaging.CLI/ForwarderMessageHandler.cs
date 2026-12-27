using System.Globalization;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using GodotTools.IdeMessaging.Utils;

namespace GodotTools.IdeMessaging.CLI
{
    public class ForwarderMessageHandler : IMessageHandler
    {
        private readonly StreamWriter _outputWriter;
        private readonly SemaphoreSlim _outputWriteSemaphore = new SemaphoreSlim(1);

        public ForwarderMessageHandler(StreamWriter outputWriter)
        {
            this._outputWriter = outputWriter;
        }

        public async Task<MessageContent> HandleRequest(Peer peer, string id, MessageContent content, ILogger logger)
        {
            await WriteRequestToOutput(id, content);
            return new MessageContent(MessageStatus.RequestNotSupported, "null");
        }

        private async Task WriteRequestToOutput(string id, MessageContent content)
        {
            using (await _outputWriteSemaphore.UseAsync())
            {
                await _outputWriter.WriteLineAsync("======= Request =======");
                await _outputWriter.WriteLineAsync(id);
                await _outputWriter.WriteLineAsync(content.Body.Count(c => c == '\n').ToString(CultureInfo.InvariantCulture));
                await _outputWriter.WriteLineAsync(content.Body);
                await _outputWriter.WriteLineAsync("=======================");
                await _outputWriter.FlushAsync();
            }
        }

        public async Task WriteResponseToOutput(string id, MessageContent content)
        {
            using (await _outputWriteSemaphore.UseAsync())
            {
                await _outputWriter.WriteLineAsync("======= Response =======");
                await _outputWriter.WriteLineAsync(id);
                await _outputWriter.WriteLineAsync(content.Body.Count(c => c == '\n').ToString(CultureInfo.InvariantCulture));
                await _outputWriter.WriteLineAsync(content.Body);
                await _outputWriter.WriteLineAsync("========================");
                await _outputWriter.FlushAsync();
            }
        }

        public async Task WriteLineToOutput(string eventName)
        {
            using (await _outputWriteSemaphore.UseAsync())
                await _outputWriter.WriteLineAsync($"======= {eventName} =======");
        }
    }
}
