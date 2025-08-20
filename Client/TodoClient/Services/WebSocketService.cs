using System;
using System.Net.WebSockets;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;

namespace TodoClient.Services
{
    public class WebSocketService : IDisposable
    {
        private ClientWebSocket? _webSocket;
        private CancellationTokenSource? _cancellationTokenSource;
        
        public event Action<JObject>? MessageReceived;
        public event Action? Connected;
        public event Action? Disconnected;
        
        public async Task ConnectAsync(string uri)
        {
            _webSocket = new ClientWebSocket();
            _cancellationTokenSource = new CancellationTokenSource();
            
            await _webSocket.ConnectAsync(new Uri(uri), _cancellationTokenSource.Token);
            Connected?.Invoke();
            
            // Start listening for messages
            _ = Task.Run(async () => await ReceiveLoop());
        }
        
        public async Task SendAsync(object message)
        {
            if (_webSocket?.State != WebSocketState.Open) return;
            
            var json = JsonConvert.SerializeObject(message);
            var bytes = Encoding.UTF8.GetBytes(json);
            
            if (_cancellationTokenSource != null)
            {
                await _webSocket.SendAsync(
                    new ArraySegment<byte>(bytes), 
                    WebSocketMessageType.Text, 
                    true, 
                    _cancellationTokenSource.Token);
            }
        }
        
        private async Task ReceiveLoop()
        {
            var buffer = new byte[4096];
            
            while (_webSocket?.State == WebSocketState.Open)
            {
                try
                {
                    if (_cancellationTokenSource != null)
                    {
                        var result = await _webSocket.ReceiveAsync(
                            new ArraySegment<byte>(buffer), 
                            _cancellationTokenSource.Token);
                        
                        if (result.MessageType == WebSocketMessageType.Text)
                        {
                            var message = Encoding.UTF8.GetString(buffer, 0, result.Count);
                            var json = JObject.Parse(message);
                            MessageReceived?.Invoke(json);
                        }
                    }
                }
                catch (OperationCanceledException)
                {
                    break;
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"Error receiving message: {ex.Message}");
                    break;
                }
            }
            
            Disconnected?.Invoke();
        }
        
        public void Dispose()
        {
            _cancellationTokenSource?.Cancel();
            _webSocket?.Dispose();
            _cancellationTokenSource?.Dispose();
        }
    }
}