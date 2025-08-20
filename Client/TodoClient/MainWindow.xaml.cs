using System;
using System.Collections.ObjectModel;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using Newtonsoft.Json.Linq;
using TodoClient.Models;
using TodoClient.Services;

namespace TodoClient
{
    public partial class MainWindow : Window
    {
        private WebSocketService? _webSocketService;
        private ObservableCollection<TodoItem> _todoItems;
        
        public MainWindow()
        {
            InitializeComponent();
            
            _todoItems = new ObservableCollection<TodoItem>();
            TodoListView.ItemsSource = _todoItems;
            
            _webSocketService = new WebSocketService();
            _webSocketService.MessageReceived += OnMessageReceived;
            _webSocketService.Connected += OnConnected;
            _webSocketService.Disconnected += OnDisconnected;
            
            ConnectToServer();
        }
        
        private async void ConnectToServer()
        {
            try
            {
                if (_webSocketService != null)
                {
                    await _webSocketService.ConnectAsync("ws://localhost:8081");
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Failed to connect to server: {ex.Message}", "Connection Error");
            }
        }
        
        private void OnConnected()
        {
            Dispatcher.Invoke(() =>
            {
                StatusTextBlock.Text = "Connected";
                StatusTextBlock.Foreground = System.Windows.Media.Brushes.Green;
                AddButton.IsEnabled = true;
            });
            
            // Request current todo list - using the correct action format
            _webSocketService?.SendAsync(new { action = "get_todos" });
        }
        
        private void OnDisconnected()
        {
            Dispatcher.Invoke(() =>
            {
                StatusTextBlock.Text = "Disconnected";
                StatusTextBlock.Foreground = System.Windows.Media.Brushes.Red;
                AddButton.IsEnabled = false;
            });
        }
        
        private void OnMessageReceived(JObject message)
        {
            Dispatcher.Invoke(() =>
            {
                var messageType = message["type"]?.ToString();
                Console.WriteLine($"Received message type: {messageType}");
                Console.WriteLine($"Full message: {message.ToString()}");
                
                switch (messageType)
                {
                    case "initial_todos":
                        HandleInitialTodos(message);
                        break;
                    case "get_todos_response":
                        HandleGetTodosResponse(message);
                        break;
                    case "todo_added":
                        HandleTodoAdded(message);
                        break;
                    case "add_todo_response":
                        HandleAddTodoResponse(message);
                        break;
                    case "todo_updated":
                        HandleTodoUpdated(message);
                        break;
                    case "update_todo_response":
                        HandleUpdateTodoResponse(message);
                        break;
                    case "error":
                        HandleError(message);
                        break;
                }
                
                UpdateItemCount();
            });
        }
        
        private void HandleInitialTodos(JObject message)
        {
            _todoItems.Clear();
            var data = message["data"];
            var todos = data?["todos"] as JArray;
            
            if (todos != null)
            {
                foreach (var item in todos)
                {
                    if (item is JObject itemObj)
                    {
                        var todoItem = CreateTodoItemFromServer(itemObj);
                        _todoItems.Add(todoItem);
                    }
                }
            }
        }
        
        private void HandleGetTodosResponse(JObject message)
        {
            _todoItems.Clear();
            var data = message["data"];
            var todos = data?["todos"] as JArray;
            
            if (todos != null)
            {
                foreach (var item in todos)
                {
                    if (item is JObject itemObj)
                    {
                        var todoItem = CreateTodoItemFromServer(itemObj);
                        _todoItems.Add(todoItem);
                    }
                }
            }
        }
        
        private void HandleTodoAdded(JObject message)
        {
            var item = message["data"] as JObject;
            if (item != null)
            {
                var todoItem = CreateTodoItemFromServer(item);
                // Check if item already exists (avoid duplicates)
                if (!_todoItems.Any(x => x.Id == todoItem.Id))
                {
                    _todoItems.Add(todoItem);
                }
            }
        }
        
        private void HandleAddTodoResponse(JObject message)
        {
            var item = message["data"] as JObject;
            if (item != null && !item.ContainsKey("error"))
            {
                var todoItem = CreateTodoItemFromServer(item);
                // Check if item already exists (avoid duplicates)
                if (!_todoItems.Any(x => x.Id == todoItem.Id))
                {
                    _todoItems.Add(todoItem);
                }
            }
        }
        
        private void HandleTodoUpdated(JObject message)
        {
            var item = message["data"] as JObject;
            if (item != null)
            {
                var id = item["id"]?.Value<int>() ?? 0;
                
                var existingItem = _todoItems.FirstOrDefault(x => x.Id == id);
                if (existingItem != null)
                {
                    existingItem.IsCompleted = item["completed"]?.Value<bool>() ?? false;
                }
            }
        }
        
        private void HandleUpdateTodoResponse(JObject message)
        {
            var item = message["data"] as JObject;
            if (item != null && !item.ContainsKey("error"))
            {
                var id = item["id"]?.Value<int>() ?? 0;
                
                var existingItem = _todoItems.FirstOrDefault(x => x.Id == id);
                if (existingItem != null)
                {
                    existingItem.IsCompleted = item["completed"]?.Value<bool>() ?? false;
                }
            }
        }
        
        private void HandleError(JObject message)
        {
            var error = message["data"]?["message"]?.ToString() ?? "Unknown error";
            MessageBox.Show($"Server error: {error}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
        }
        
        private TodoItem CreateTodoItemFromServer(JObject itemJson)
        {
            return new TodoItem
            {
                Id = itemJson["id"]?.Value<int>() ?? 0,
                Description = itemJson["description"]?.ToString() ?? "",
                IsCompleted = itemJson["completed"]?.Value<bool>() ?? false
            };
        }
        
        private async void AddButton_Click(object sender, RoutedEventArgs e)
        {
            var description = NewItemTextBox.Text.Trim();
            if (string.IsNullOrEmpty(description)) return;
            
            Console.WriteLine($"Adding todo: {description}");
            
            if (_webSocketService != null)
            {
                await _webSocketService.SendAsync(new 
                { 
                    action = "add_todo",
                    data = new { description = description }
                });
            }
            
            NewItemTextBox.Text = "";
        }
        
        private void NewItemTextBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Enter)
            {
                AddButton_Click(sender, e);
            }
        }
        
        private async void CheckBox_Changed(object sender, RoutedEventArgs e)
        {
            var checkBox = sender as CheckBox;
            var todoItem = checkBox?.DataContext as TodoItem;
            
            if (todoItem != null && _webSocketService != null)
            {
                Console.WriteLine($"Updating todo {todoItem.Id}: completed = {todoItem.IsCompleted}");
                
                await _webSocketService.SendAsync(new 
                { 
                    action = "update_todo",
                    data = new 
                    { 
                        id = todoItem.Id,
                        completed = todoItem.IsCompleted
                    }
                });
            }
        }
        
        private void UpdateItemCount()
        {
            var completed = _todoItems.Count(x => x.IsCompleted);
            var total = _todoItems.Count;
            ItemCountTextBlock.Text = $"{completed}/{total} items completed";
        }
        
        protected override void OnClosing(System.ComponentModel.CancelEventArgs e)
        {
            _webSocketService?.Dispose();
            base.OnClosing(e);
        }
    }
}