import subprocess
from flask import Flask, request, jsonify, send_from_directory

app = Flask(__name__, static_folder="web-app", static_url_path="")

@app.route("/")
def index():
    return send_from_directory("web-app", "index.html")

@app.route("/run", methods=["POST"])
def run_c_backend():
    user_input = request.json.get("input", "")
    # Runs your compiled C/C++ executable and captures its printf/cout output
    result = subprocess.run(
        ["./solar_backend"],
        input=str(user_input),
        text=True,
        capture_output=True
    )
    return jsonify({"output": result.stdout, "error": result.stderr})

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=10000)
