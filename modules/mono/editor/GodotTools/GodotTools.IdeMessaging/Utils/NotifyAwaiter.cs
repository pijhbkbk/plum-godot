// ReSharper disable ParameterHidesMember
// ReSharper disable UnusedMember.Global

using System;
using System.Runtime.CompilerServices;

namespace GodotTools.IdeMessaging.Utils
{
    public class NotifyAwaiter<T> : INotifyCompletion
    {
        private Action? _continuation;
        private Exception? _exception;
        private T? _result;

        public bool IsCompleted { get; private set; }

        public T GetResult()
        {
            if (_exception != null)
                throw _exception;
            return _result!;
        }

        public void OnCompleted(Action continuation)
        {
            if (this._continuation != null)
                throw new InvalidOperationException("This awaiter already has a continuation.");
            this._continuation = continuation;
        }

        public void SetResult(T result)
        {
            if (IsCompleted)
                throw new InvalidOperationException("This awaiter is already completed.");

            IsCompleted = true;
            this._result = result;

            _continuation?.Invoke();
        }

        public void SetException(Exception exception)
        {
            if (IsCompleted)
                throw new InvalidOperationException("This awaiter is already completed.");

            IsCompleted = true;
            this._exception = exception;

            _continuation?.Invoke();
        }

        public NotifyAwaiter<T> Reset()
        {
            _continuation = null;
            _exception = null;
            _result = default(T);
            IsCompleted = false;
            return this;
        }

        public NotifyAwaiter<T> GetAwaiter()
        {
            return this;
        }
    }
}
