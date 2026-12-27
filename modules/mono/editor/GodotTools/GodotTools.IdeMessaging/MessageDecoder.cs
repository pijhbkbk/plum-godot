using System;
using System.Text;

namespace GodotTools.IdeMessaging
{
    public class MessageDecoder
    {
        private class DecodedMessage
        {
            public MessageKind? Kind;
            public string? Id;
            public MessageStatus? Status;
            public readonly StringBuilder Body = new StringBuilder();
            public uint? PendingBodyLines;

            public void Clear()
            {
                Kind = null;
                Id = null;
                Status = null;
                Body.Clear();
                PendingBodyLines = null;
            }

            public Message ToMessage()
            {
                if (!Kind.HasValue || Id == null || !Status.HasValue ||
                    !PendingBodyLines.HasValue || PendingBodyLines.Value > 0)
                    throw new InvalidOperationException();

                return new Message(Kind.Value, Id, new MessageContent(Status.Value, Body.ToString()));
            }
        }

        public enum State
        {
            Decoding,
            Decoded,
            Errored
        }

        private readonly DecodedMessage _messageBeingDecoded = new DecodedMessage();

        public State Decode(string messageLine, out Message? decodedMessage)
        {
            decodedMessage = null;

            if (!_messageBeingDecoded.Kind.HasValue)
            {
                if (!Enum.TryParse(messageLine, ignoreCase: true, out MessageKind kind))
                {
                    _messageBeingDecoded.Clear();
                    return State.Errored;
                }

                _messageBeingDecoded.Kind = kind;
            }
            else if (_messageBeingDecoded.Id == null)
            {
                _messageBeingDecoded.Id = messageLine;
            }
            else if (_messageBeingDecoded.Status == null)
            {
                if (!Enum.TryParse(messageLine, ignoreCase: true, out MessageStatus status))
                {
                    _messageBeingDecoded.Clear();
                    return State.Errored;
                }

                _messageBeingDecoded.Status = status;
            }
            else if (_messageBeingDecoded.PendingBodyLines == null)
            {
                if (!uint.TryParse(messageLine, out uint pendingBodyLines))
                {
                    _messageBeingDecoded.Clear();
                    return State.Errored;
                }

                _messageBeingDecoded.PendingBodyLines = pendingBodyLines;
            }
            else
            {
                if (_messageBeingDecoded.PendingBodyLines > 0)
                {
                    _messageBeingDecoded.Body.AppendLine(messageLine);
                    _messageBeingDecoded.PendingBodyLines -= 1;
                }
                else
                {
                    decodedMessage = _messageBeingDecoded.ToMessage();
                    _messageBeingDecoded.Clear();
                    return State.Decoded;
                }
            }

            return State.Decoding;
        }
    }
}
