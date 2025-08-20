using System.ComponentModel;

namespace TodoClient.Models
{
    public class TodoItem : INotifyPropertyChanged
    {
        private bool _isCompleted;
        
        public int Id { get; set; }
        public string Description { get; set; } = "";
        
        public bool IsCompleted 
        { 
            get => _isCompleted;
            set 
            {
                _isCompleted = value;
                OnPropertyChanged(nameof(IsCompleted));
                OnPropertyChanged(nameof(Status));
            }
        }
        
        public string Status => IsCompleted ? "Completed" : "Pending";

        public event PropertyChangedEventHandler? PropertyChanged;
        
        protected virtual void OnPropertyChanged(string propertyName)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }
    }
}