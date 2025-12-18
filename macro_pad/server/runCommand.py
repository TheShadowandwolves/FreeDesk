# this file is to run commands given by the keybinds and execute them on the system
# it is called by server.py when a keybind command is received
# it supports opening files, launching applications, and running shell commands (open, launch, cmd)
import os
import subprocess

def run_command(command_type, command_action):
    """
    Run a command based on its type and action.
    
    Args:
        command_type: Type of the command ('open', 'launch', 'cmd')
        command_action: The action to perform (file path, application name, shell command)
    """
    try:
        if command_type == "open":
            # Open a file with the default application
            if os.path.exists(command_action):
                os.startfile(command_action)
            else:
                print(f"Error: File not found at {command_action}")
        elif command_type == "launch":
            # Launch an application, requires full path
            if os.path.exists(command_action):
                subprocess.Popen([command_action])
            else:
                print(f"Error: Application not found at {command_action}")
            
        elif command_type == "cmd":
            # Run a shell command
            subprocess.Popen(command_action, shell=True)
        else:
            print(f"Error: Unknown command type '{command_type}'")
    except Exception as e:
        print(f"Error executing command '{command_type}': {e}")


# get commands from keybinds and run them
def execute_keybind(keybind: dict):
    """
    Execute a keybind command.
    
    Args:
        keybind: A dictionary with 'type' and 'action' keys
    """
    command_type = keybind.get("type")
    command_action = keybind.get("action")
    command_repeat = keybind.get("repeat", False)
    command_delay = keybind.get("delay", 0)
    if command_type and command_action:
        #d delay if specified
        if command_delay > 0:
            import time
            time.sleep(command_delay / 1000.0)  # delay is in milliseconds
        if command_repeat:
            import threading
            # run in a separate thread to avoid blocking
            threading.Thread(target=run_command, args=(command_type, command_action), daemon=True).start()
        else:
            run_command(command_type, command_action)
    else:
        print("Error: Keybind must have 'type' and 'action'")