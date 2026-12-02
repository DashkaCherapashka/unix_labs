import redis
import time
import json
import os
import signal
import sys

shutdown_requested = False


def handle_signal(signum, frame):
    global shutdown_requested
    print(f"Worker {os.uname().nodename} received signal {signum}, will finish current task and stop...")
    shutdown_requested = True


def process_task(task_data):
    print(f"Worker {os.uname().nodename} processing task: {task_data}")
    time.sleep(5)
    print(f"Task {task_data['id']} completed by {os.uname().nodename}")


if __name__ == '__main__':
    signal.signal(signal.SIGTERM, handle_signal)
    signal.signal(signal.SIGINT, handle_signal)

    redis_client = redis.Redis(host='redis', port=6379, db=0)
    print(f"Worker {os.uname().nodename} started, waiting for tasks...")

    while not shutdown_requested:
        result = redis_client.brpop('task_queue', timeout=1)
        if result is None:
            continue

        _, task_bytes = result

        if shutdown_requested:
            redis_client.lpush('task_queue', task_bytes)
            print(f"Worker {os.uname().nodename} returning task to queue before shutdown")
            break

        task_data = json.loads(task_bytes.decode('utf-8'))
        process_task(task_data)

    print(f"Worker {os.uname().nodename} shut down gracefully.")
    sys.exit(0)
