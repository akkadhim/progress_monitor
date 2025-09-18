import time
import json
import threading
import paho.mqtt.client as paho
from paho import mqtt
from queue import Queue, Empty

class IoTProgressSender:
    """A reusable MQTT client for sending progress updates to IoT topics."""
    
    def __init__(self, broker=None, port=8883, username=None, password=None):
        # Default to your HiveMQ Cloud config if not provided
        self.broker = broker or "BRING_YOUR_OWN_HIVEMQ_CLOUD_BROKER"
        self.port = port
        self.username = username or "BRING_YOUR_OWN_HIVEMQ_CLOUD_USERNAME"
        self.password = password or "BRING_YOUR_OWN_HIVEMQ_CLOUD_PASSWORD"

        self.client = None
        self.connected = False
        self.message_queue = Queue()
        self.worker_thread = None
        self.running = False
        
    def _on_connect(self, client, userdata, flags, rc, properties=None):
        if rc == 0:
            self.connected = True
            print(f"IoT Progress Sender: Connected to {self.broker}")
        else:
            print(f"IoT Progress Sender: Failed to connect, return code {rc}")

    def _worker_loop(self):
        """Background worker to handle message publishing."""
        while self.running:
            try:
                # Get message from queue with timeout
                topic, payload = self.message_queue.get(timeout=0.1)
                
                if self.connected:
                    self.client.publish(topic, payload, qos=1, retain=False)
                else:
                    print(f"IoT Progress Sender: Not connected, dropping message to {topic}")
                    
                self.message_queue.task_done()
                
            except Empty:
                continue
            except Exception as e:
                print(f"IoT Progress Sender: Error in worker loop: {e}")

    def connect(self):
        """Establish connection to MQTT broker."""
        if self.client is not None:
            return  # Already initialized
            
        self.client = paho.Client(client_id="", userdata=None, protocol=paho.MQTTv5)
        self.client.on_connect = self._on_connect
        self.client.on_publish = self._on_publish
        
        # Setup TLS
        self.client.tls_set(tls_version=mqtt.client.ssl.PROTOCOL_TLS)
        self.client.username_pw_set(self.username, self.password)
        
        try:
            self.client.connect(self.broker, self.port)
            self.client.loop_start()
            
            # Wait a bit for connection
            for _ in range(50):  # Wait up to 5 seconds
                if self.connected:
                    break
                time.sleep(0.1)
            
            if self.connected:
                # Start worker thread
                self.running = True
                self.worker_thread = threading.Thread(target=self._worker_loop, daemon=True)
                self.worker_thread.start()
                return True
            else:
                print("IoT Progress Sender: Failed to connect within timeout")
                return False
                
        except Exception as e:
            print(f"IoT Progress Sender: Connection error: {e}")
            return False

    def send_iot(self, topic_name, values):
        """
        Send progress values to specified topic.
        
        Args:
            topic_name (str): MQTT topic name
            values (dict or list or int or float): Progress data to send
        """
        if not self.running:
            print("IoT Progress Sender: Not connected. Call connect() first.")
            return False
            
        # Convert various input types to consistent format
        if isinstance(values, (int, float)):
            payload_data = {"progress": values}
        elif isinstance(values, list):
            payload_data = {"values": values}
        elif isinstance(values, dict):
            payload_data = values
        else:
            payload_data = {"data": str(values)}
            
        # Add timestamp
        payload_data["timestamp"] = time.time()
        
        payload = json.dumps(payload_data)
        
        # Queue the message for background publishing
        self.message_queue.put((topic_name, payload))
        return True

    def disconnect(self):
        """Clean up and disconnect."""
        self.running = False
        
        if self.worker_thread and self.worker_thread.is_alive():
            self.worker_thread.join(timeout=1.0)
            
        if self.client:
            self.client.loop_stop()
            self.client.disconnect()
            
        self.connected = False
        print("IoT Progress Sender: Disconnected")

    def __enter__(self):
        """Context manager entry."""
        self.connect()
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        """Context manager exit."""
        self.disconnect()

# Global instance for convenience
_global_sender = None

def get_global_sender():
    """Get or create the global IoT progress sender instance."""
    global _global_sender
    if _global_sender is None:
        _global_sender = IoTProgressSender()
        _global_sender.connect()
    return _global_sender

def send_iot(topic_name, values):
    """
    Convenience function to send progress using global sender.
    
    Args:
        topic_name (str): MQTT topic name
        values (dict or list or int or float): Progress data to send
    """
    sender = get_global_sender()
    return sender.send_iot(topic_name, values)

def cleanup_global_sender():
    """Clean up the global sender."""
    global _global_sender
    if _global_sender:
        _global_sender.disconnect()
        _global_sender = None

# Example: Server-side progress monitoring
# for i in range(100): send_iot("build/progress", i); time.sleep(1)  # Build progress
# send_iot("server/status", [cpu_usage, memory_usage, disk_usage])    # System metrics  
# send_iot("ml/training", {"epoch": epoch, "loss": loss, "accuracy": acc})  # ML training