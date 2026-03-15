import 'dart:async';
import 'dart:convert';
import 'package:mqtt_client/mqtt_client.dart';
import 'package:mqtt_client/mqtt_server_client.dart';

/// MQTT service that talks to RPi Pico W via the TCP–MQTT bridge.
/// Bridge topics (see RPiPicoW/pyscript/tcp_mqtt_bridge.py):
/// - picow/from_device: messages FROM Pico W (subscribe)
/// - picow/to_device: messages TO Pico W (publish)
class MqttService {
  MqttServerClient? _client;
  final StreamController<String> _fromDeviceController =
      StreamController<String>.broadcast();
  Stream<String> get fromDevice => _fromDeviceController.stream;

  static const String topicFromDevice = 'picow/from_device';
  static const String topicToDevice = 'picow/to_device';

  bool get isConnected => _client?.connectionStatus?.state == MqttConnectionState.connected;

  Future<bool> connect({
    required String host,
    int port = 1883,
    String? username,
    String? password,
    String clientId = 'picow_phone_app',
  }) async {
    _client = MqttServerClient.withPort(host, clientId, port);
    _client!.logging(on: false);
    _client!.keepAlivePeriod = 60;
    _client!.autoReconnect = true;
    _client!.onDisconnected = _onDisconnected;
    _client!.onConnected = _onConnected;

    if (username != null && username.isNotEmpty) {
      _client!.connectionMessage = MqttConnectMessage()
          .withClientIdentifier(clientId)
          .startClean()
          .withWillTopic('picow/status')
          .withWillMessage('offline')
          .withWillQos(MqttQos.atLeastOnce);
      _client!.connectionMessage?.authenticateAs(username, password ?? '');
    }

    try {
      final status = await _client!.connect();
      if (status?.state == MqttConnectionState.connected) {
        _client!.subscribe(topicFromDevice, MqttQos.atLeastOnce);
        _client!.updates?.listen(_onMessage);
        return true;
      }
      return false;
    } catch (e) {
      return false;
    }
  }

  void _onConnected() {}

  void _onDisconnected() {}

  void _onMessage(List<MqttReceivedMessage<MqttMessage>> messages) {
    for (final msg in messages) {
      final rec = msg.payload as MqttPublishMessage;
      final topic = msg.topic;
      if (topic == topicFromDevice) {
        final payload = utf8.decode(rec.payload.message);
        _fromDeviceController.add(payload);
      }
    }
  }

  bool sendToDevice(String message) {
    if (!isConnected || _client == null) return false;
    final builder = MqttClientPayloadBuilder();
    builder.addString(message);
    _client!.publishMessage(topicToDevice, MqttQos.atLeastOnce, builder.payload!);
    return true;
  }

  void disconnect() {
    _client?.disconnect();
    _client = null;
  }

  void dispose() {
    disconnect();
    _fromDeviceController.close();
  }
}
