from flask import Flask, request, jsonify
from flask_cors import CORS
import subprocess
import os
import json
import sys

app = Flask(__name__)
CORS(app)  # Enable CORS for all routes

# Get the directory where this script is located
BASE_DIR = os.path.dirname(os.path.abspath(__file__))

# Determine the correct executable name based on the Operating System
# CHANGE THIS: Your executable is a.exe, not upi_backend.exe
executable_name = "a.exe" if sys.platform == "win32" else "a"
executable_path = os.path.join(BASE_DIR, executable_name)

print("=== Digital Wallet Server Starting ===")
print(f"📁 Base directory: {BASE_DIR}")
print(f"⚙️ Backend executable: {executable_path}")
print(f"✅ Executable exists: {os.path.exists(executable_path)}")
print("=" * 40)

@app.route('/')
def serve_index():
    """Serve the main HTML file"""
    try:
        with open('index.html', 'r', encoding='utf-8') as f:
            return f.read()
    except FileNotFoundError:
        return "Error: index.html not found. Please make sure the file exists.", 404

@app.route('/api', methods=['POST', 'OPTIONS'])
def api_handler():
    """Handle all API requests"""
    if request.method == 'OPTIONS':
        return '', 200
        
    # Variable to store original directory
    original_dir = None
        
    try:
        # ============= FIX: CHANGE TO CORRECT DIRECTORY =============
        original_dir = os.getcwd()  # Save original directory
        print(f"\n📁 [API CALL STARTED]")
        print(f"📁 Original directory: {original_dir}")
        
        # Change to the directory where files are located
        os.chdir(BASE_DIR)
        current_dir = os.getcwd()
        print(f"📁 Changed to: {current_dir}")
        
        # List files to verify
        print(f"📁 Files in directory: {os.listdir('.')}")
        # ============================================================
        
        # Get JSON data from request
        data = request.get_json()
        if not data:
            # Restore directory before returning
            if original_dir:
                os.chdir(original_dir)
            return jsonify({"status": "error", "message": "No JSON data provided"}), 400
            
        command = data.get('command')
        args = data.get('args', [])

        if not command:
            # Restore directory before returning
            if original_dir:
                os.chdir(original_dir)
            return jsonify({"status": "error", "message": "Missing 'command' field"}), 400

        # Check if backend executable exists
        if not os.path.exists(executable_path):
            print(f"❌ ERROR: Executable not found at {executable_path}")
            # Restore directory before returning
            if original_dir:
                os.chdir(original_dir)
            return jsonify({
                "status": "error", 
                "message": f"Backend executable '{executable_name}' not found! Please compile the C++ code."
            })

        # ============= DEBUG: CHECK USER FILE =============
        if args and len(args) > 0:
            username = args[0]
            user_file = f"{username}.txt"
            print(f"👤 Checking user: {username}")
            print(f"📄 User file: {user_file}")
            print(f"✅ File exists: {os.path.exists(user_file)}")
            if os.path.exists(user_file):
                try:
                    with open(user_file, 'r') as f:
                        content = f.read()
                        print(f"📝 File content: {content}")
                except Exception as e:
                    print(f"⚠️ Could not read file: {e}")
        # ===================================================

        print(f"▶️ Executing command: {command} with args: {args}")

        # Build command list
        cmd_list = [executable_path, command] + [str(arg) for arg in args]
        
        print(f"🔧 Full command: {' '.join(cmd_list)}")
        
        # Execute the backend
        result = subprocess.run(
            cmd_list,
            capture_output=True,
            text=True,
            encoding='utf-8',
            timeout=10
        )

        print(f"🔙 Backend return code: {result.returncode}")
        print(f"📤 Backend stdout: {result.stdout}")
        if result.stderr:
            print(f"❌ Backend stderr: {result.stderr}")

        # ============= RESTORE ORIGINAL DIRECTORY =============
        if original_dir:
            os.chdir(original_dir)
            print(f"📁 Restored to original directory: {original_dir}")
        # ======================================================

        # Check if command was successful
        if result.returncode != 0:
            return jsonify({
                "status": "error",
                "message": f"Backend process failed with return code {result.returncode}",
                "stderr": result.stderr
            })

        # Parse JSON response from backend
        try:
            response_data = json.loads(result.stdout)
            return jsonify(response_data)
        except json.JSONDecodeError as e:
            print(f"❌ JSON Parse Error: {e}")
            return jsonify({
                "status": "error",
                "message": f"Backend returned invalid JSON: {str(e)}",
                "raw_output": result.stdout[:200]  # First 200 chars only
            })

    except subprocess.TimeoutExpired:
        print("⏰ ERROR: Backend timeout")
        # Restore directory
        if original_dir:
            os.chdir(original_dir)
        return jsonify({"status": "error", "message": "Backend process timeout"})
    except Exception as e:
        print(f"🔥 ERROR: {str(e)}")
        # Restore directory
        if original_dir:
            os.chdir(original_dir)
        return jsonify({"status": "error", "message": f"Server error: {str(e)}"})

# Test endpoint for debugging
@app.route('/debug', methods=['GET'])
def debug_info():
    """Debug endpoint to check server status"""
    info = {
        'status': 'running',
        'base_directory': BASE_DIR,
        'current_directory': os.getcwd(),
        'executable_path': executable_path,
        'executable_exists': os.path.exists(executable_path),
        'files_in_base_dir': os.listdir(BASE_DIR),
        'user_files': [f for f in os.listdir(BASE_DIR) if f.endswith('.txt')]
    }
    return jsonify(info)

if __name__ == '__main__':
    print("🚀 Server starting on http://localhost:5000")
    print("📁 Working from directory:", BASE_DIR)
    print("👆 Press Ctrl+C to stop the server")
    print("🔍 Debug info available at: http://localhost:5000/debug")
    app.run(host='0.0.0.0', port=5000, debug=True)