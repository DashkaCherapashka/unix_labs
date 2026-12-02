from flask import Flask, request, jsonify
import redis
import uuid
import os
import json
import signal
import sys
import threading

app = Flask(__name__)
redis_client = redis.Redis(host='redis', port=6379, db=0)

shutdown_requested = False


def handle_signal(signum, frame):
    global shutdown_requested
    print(f"API {os.uname().nodename} received signal {signum}, shutting down gracefully...")
    shutdown_requested = True
    threading.Thread(target=shutdown_server).start()


def shutdown_server():
    func = request.environ.get('werkzeug.server.shutdown')
    if func is not None:
        func()


@app.route('/task', methods=['POST'])
def create_task():
    if shutdown_requested:
        return jsonify({'error': 'server is shutting down'}), 503
    data = request.json
    task_id = str(uuid.uuid4())
    task_data = {'id': task_id, 'data': data.get('data', 'default'), 'host': os.uname().nodename}
    redis_client.lpush('task_queue', json.dumps(task_data))
    return jsonify({'task_id': task_id, 'status': 'queued', 'processed_by': os.uname().nodename}), 201


@app.route('/health', methods=['GET'])
def health():
    return jsonify({'status': 'healthy', 'host': os.uname().nodename}), 200


if __name__ == '__main__':
    signal.signal(signal.SIGTERM, handle_signal)
    signal.signal(signal.SIGINT, handle_signal)
    app.run(host='0.0.0.0', port=5000)
