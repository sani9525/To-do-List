# Todo Application - C++ Server & C# Client

A real-time todo application consisting of a C++ WebSocket server backend and a C# WPF client frontend. The application allows multiple clients to manage todos with real-time synchronization across all connected clients.

## Architecture Overview

- **Backend**: C++ WebSocket Server using Boost.Beast
- **Frontend**: C# WPF Application with WebSocket client
- **Communication**: WebSocket protocol with JSON message format
- **Real-time Updates**: All connected clients receive live updates when todos are modified

## Features

- ✅ Add new todos
- ✅ Mark todos as complete/incomplete
- ✅ Delete todos
- ✅ Real-time synchronization across multiple clients
- ✅ Persistent connection with automatic reconnection
- ✅ Modern WPF UI with Material Design

## Project Structure

```
Todo-App/
├── Server/                 # C++ Backend
│   ├── main.cpp           # Server entry point
│   ├── TodoServer.h       # Server header
│   ├── TodoServer.cpp     # Server implementation
│   ├── CMakeLists.txt     # CMake build configuration
│   ├── vcpkg.json         # Package dependencies
│   └── Build/             # Build directory
└── Client/                # C# Frontend
    ├── MainWindow.xaml    # UI layout
    ├── MainWindow.xaml.cs # UI logic
    ├── TodoItem.cs        # Todo data model
    ├── App.xaml           # Application resources
    ├── App.xaml.cs        # Application entry point
    └── TodoApp.csproj     # Project configuration
```

## Prerequisites

### For C++ Server

1. **Visual Studio 2022** with C++ development workload
2. **vcpkg** package manager
3. **CMake** (3.20 or higher)
4. **Git** (for vcpkg)

### For C# Client

1. **Visual Studio 2022** with .NET desktop development workload
2. **.NET 6.0 or higher**

## Build Instructions

### Setting Up vcpkg (First Time Only)

1. Clone vcpkg:
```bash
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
```

2. Add vcpkg to your system PATH:
   - Open System Environment Variables
   - Add `C:\vcpkg` to PATH

### Building the C++ Server

1. **Navigate to the server directory**:
```powershell
cd Todo-App/Server
```

2. **Create and enter build directory**:
```powershell
mkdir Build
cd Build
```

3. **Install dependencies** (automatic via vcpkg.json):
```powershell
vcpkg install
```

4. **Generate build files**:
```powershell
cmake .. -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake"
```

5. **Build the project**:
```powershell
cmake --build . --config Release
```

6. **Run the server**:
```powershell
.\Release\todo-app-server.exe
```

The server will start on port 8080 and display:
```
Todo WebSocket server started on port 8080
Todo WebSocket server is running...
Press Ctrl+C to stop the server
```

### Building the C# Client

1. **Open Visual Studio 2022**

2. **Open the solution**:
   - File → Open → Project/Solution
   - Navigate to `Todo-App/Client/TodoApp.csproj`

3. **Restore NuGet packages**:
   - Right-click on solution → Restore NuGet Packages
   - Or use: `dotnet restore`

4. **Build the solution**:
   - Build → Build Solution (Ctrl+Shift+B)
   - Or use: `dotnet build`

5. **Run the application**:
   - Press F5 or click Start
   - Or use: `dotnet run`

## Running the Application

1. **Start the C++ Server first**:
```powershell
cd Todo-App/Server/Build
.\Release\todo-app-server.exe
```

2. **Start one or more C# Clients**:
   - Run from Visual Studio (F5)
   - Or run the built executable from `bin/Debug/net6.0-windows/`

3. **Test real-time synchronization**:
   - Open multiple client instances
   - Add/modify/delete todos in one client
   - See changes appear instantly in all other clients

## Dependencies

### C++ Server Dependencies (managed by vcpkg)

- **boost-beast**: WebSocket and HTTP functionality
- **boost-system**: System utilities
- **boost-thread**: Threading support
- **nlohmann-json**: JSON parsing and serialization

### C# Client Dependencies (managed by NuGet)

- **MaterialDesignThemes**: Modern UI components
- **MaterialDesignColors**: Color palette for UI
- **ClientWebSocket**: Built-in .NET WebSocket client
- **Newtonsoft.Json**: JSON serialization

## Design Choices & Explanations

### Communication Protocol: WebSocket with JSON

**Why WebSocket over HTTP REST?**
- **Real-time Updates**: WebSocket provides bidirectional, persistent connection for instant updates across all clients
- **Lower Latency**: No need to establish new connections for each request
- **Better User Experience**: Changes appear immediately without polling or manual refresh

**Why JSON over Binary Protocols?**
- **Simplicity**: Easy to debug and understand message format
- **Cross-platform**: Works seamlessly between C++ and C#
- **Extensibility**: Easy to add new message types and fields

### Architecture Decisions

**C++ Server with Boost.Beast**
- **Performance**: C++ provides high performance for server applications
- **Boost.Beast**: Modern, header-only library with excellent WebSocket support
- **Thread Safety**: Uses mutexes and atomic operations for concurrent client handling
- **Memory Management**: Smart pointers for automatic resource cleanup

**C# WPF Client**
- **Rich UI**: WPF provides excellent desktop application capabilities
- **Material Design**: Modern, intuitive user interface
- **Async/Await**: Non-blocking WebSocket operations for responsive UI
- **MVVM Pattern**: Separates UI logic from business logic

### Challenges Faced & Solutions

1. **WebSocket Library Selection**
   - **Challenge**: Initial attempt to use websocketpp failed due to vcpkg compatibility
   - **Solution**: Switched to Boost.Beast, which provided better integration and is actively maintained

2. **Real-time Synchronization**
   - **Challenge**: Ensuring all clients stay synchronized without conflicts
   - **Solution**: Server broadcasts all changes to all connected clients; clients update UI immediately upon receiving updates

3. **Connection Management**
   - **Challenge**: Handling client disconnections gracefully
   - **Solution**: Implemented proper session management with automatic cleanup and error handling

4. **Cross-platform Communication**
   - **Challenge**: Ensuring C++ and C# can communicate seamlessly
   - **Solution**: Standardized JSON message format with clear action types and data structures

## Message Protocol

### Client to Server Messages
```json
{
  "action": "add_todo",
  "data": {
    "text": "Buy groceries",
    "completed": false
  }
}
```

### Server to Client Messages
```json
{
  "type": "todo_added",
  "data": {
    "id": 1,
    "text": "Buy groceries",
    "completed": false
  }
}
```

### Supported Actions
- `add_todo`: Add a new todo
- `update_todo`: Update existing todo (toggle completion)
- `delete_todo`: Delete a todo
- `get_todos`: Get all todos (sent on connection)

## Troubleshooting

### Server Issues

**"cmake not recognized"**
- Install CMake and add to system PATH
- Restart PowerShell after installation

**"vcpkg not recognized"**
- Ensure vcpkg is properly installed and added to PATH
- Run `vcpkg integrate install`

**Port 8080 already in use**
- Change port in `main.cpp` (line with `TodoServer server(8080)`)
- Update client connection URL accordingly

### Client Issues

**"Cannot connect to server"**
- Ensure C++ server is running first
- Check if server is listening on correct port (8080)
- Verify firewall settings

**UI not responsive**
- Check WebSocket connection status
- Restart both server and client

## Future Enhancements

- [ ] Data persistence (database integration)
- [ ] User authentication and authorization
- [ ] Todo categories and priorities
- [ ] File attachment support
- [ ] Mobile client applications
- [ ] Docker containerization
- [ ] HTTPS/WSS support for production

## 📞 Support

If you encounter any issues:
1. Check the console outputs for error messages
2. Verify all dependencies are installed correctly
3. Ensure firewall isn't blocking the WebSocket connection (port 8081)
4. Check that both applications are using the same port configuration

---

**Author:** SANI KUMAR
**Date:** 20-8-2025
**Version:** 1.0.0