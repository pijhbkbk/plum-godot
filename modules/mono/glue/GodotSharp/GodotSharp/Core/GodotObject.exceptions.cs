using System;
using System.Globalization;
using System.Text;

#nullable enable

namespace Godot
{
    public partial class GodotObject
    {
        public class NativeMemberNotFoundException : Exception
        {
            public NativeMemberNotFoundException()
            {
            }

            public NativeMemberNotFoundException(string? message) : base(message)
            {
            }

            public NativeMemberNotFoundException(string? message, Exception? innerException)
                : base(message, innerException)
            {
            }
        }

        public class NativeConstructorNotFoundException : NativeMemberNotFoundException
        {
            private readonly string? _nativeClassName;

            // ReSharper disable once InconsistentNaming
            private const string ConstructorNotFoundMessage = "Unable to find the native constructor.";

            public NativeConstructorNotFoundException()
                : base(ConstructorNotFoundMessage)
            {
            }

            public NativeConstructorNotFoundException(string? nativeClassName)
                : this(ConstructorNotFoundMessage, nativeClassName)
            {
            }

            public NativeConstructorNotFoundException(string? message, Exception? innerException)
                : base(message, innerException)
            {
            }

            public NativeConstructorNotFoundException(string? message, string? nativeClassName)
                : base(message)
            {
                _nativeClassName = nativeClassName;
            }

            public NativeConstructorNotFoundException(string? message, string? nativeClassName, Exception? innerException)
                : base(message, innerException)
            {
                _nativeClassName = nativeClassName;
            }

            public override string Message
            {
                get
                {
                    StringBuilder sb;
                    if (string.IsNullOrEmpty(base.Message))
                    {
                        sb = new(ConstructorNotFoundMessage);
                    }
                    else
                    {
                        sb = new(base.Message);
                    }

                    if (!string.IsNullOrEmpty(_nativeClassName))
                    {
                        sb.Append(CultureInfo.InvariantCulture, $" (Method '{_nativeClassName}')");
                    }

                    return sb.ToString();
                }
            }
        }

        public class NativeMethodBindNotFoundException : NativeMemberNotFoundException
        {
            private readonly string? _nativeMethodName;

            // ReSharper disable once InconsistentNaming
            private const string MethodBindNotFoundMessage = "Unable to find the native method bind.";

            public NativeMethodBindNotFoundException()
                : base(MethodBindNotFoundMessage)
            {
            }

            public NativeMethodBindNotFoundException(string? nativeMethodName)
                : this(MethodBindNotFoundMessage, nativeMethodName)
            {
            }

            public NativeMethodBindNotFoundException(string? message, Exception? innerException)
                : base(message, innerException)
            {
            }

            public NativeMethodBindNotFoundException(string? message, string? nativeMethodName)
                : base(message)
            {
                _nativeMethodName = nativeMethodName;
            }

            public NativeMethodBindNotFoundException(string? message, string? nativeMethodName, Exception? innerException)
                : base(message, innerException)
            {
                _nativeMethodName = nativeMethodName;
            }

            public override string Message
            {
                get
                {
                    StringBuilder sb;
                    if (string.IsNullOrEmpty(base.Message))
                    {
                        sb = new(MethodBindNotFoundMessage);
                    }
                    else
                    {
                        sb = new(base.Message);
                    }

                    if (!string.IsNullOrEmpty(_nativeMethodName))
                    {
                        sb.Append(CultureInfo.InvariantCulture, $" (Method '{_nativeMethodName}')");
                    }

                    return sb.ToString();
                }
            }
        }
    }
}
