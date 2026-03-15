import 'dart:async';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart'; // FilteringTextInputFormatter for port
import '../services/mqtt_service.dart';

class HomeScreen extends StatefulWidget {
  const HomeScreen({super.key});

  @override
  State<HomeScreen> createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  final MqttService _mqtt = MqttService();
  final List<String> _log = [];
  StreamSubscription<String>? _sub;
  bool _connecting = false;
  bool _led0On = false;
  bool _led1On = false;

  final TextEditingController _hostController = TextEditingController(text: '192.168.1.100');
  final TextEditingController _portController = TextEditingController(text: '1883');

  @override
  void initState() {
    super.initState();
    _sub = _mqtt.fromDevice.listen((msg) {
      if (mounted) setState(() => _log.add('Pico W: $msg'));
    });
  }

  @override
  void dispose() {
    _sub?.cancel();
    _mqtt.dispose();
    _hostController.dispose();
    _portController.dispose();
    super.dispose();
  }

  Future<void> _connect() async {
    final host = _hostController.text.trim();
    if (host.isEmpty) {
      setState(() => _log.add('Enter broker host (e.g. RPi IP).'));
      return;
    }
    final port = int.tryParse(_portController.text.trim()) ?? 1883;
    setState(() {
      _connecting = true;
      _log.add('Connecting to $host:$port...');
    });
    final ok = await _mqtt.connect(host: host, port: port);
    setState(() {
      _connecting = false;
      if (ok) {
        _log.add('Connected. Use toggles to control LEDs on Pico W.');
      } else {
        _log.add('Connection failed. Is broker running on RPi?');
      }
    });
  }

  void _addLog(String s) {
    setState(() => _log.add(s));
  }

  void _setLed(int pin, bool on) {
    if (!_mqtt.isConnected) {
      _addLog('Not connected. Enter RPi IP and tap Connect.');
      return;
    }
    final val = on ? '1' : '0';
    final ok = _mqtt.sendToDevice('gpio,$pin,$val');
    if (ok) {
      setState(() {
        if (pin == 0) _led0On = on;
        if (pin == 1) _led1On = on;
      });
      _addLog('LED $pin: ${on ? "ON" : "OFF"}');
    } else {
      _addLog('Send failed.');
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('Pico W Remote'),
        backgroundColor: Theme.of(context).colorScheme.inversePrimary,
      ),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          const Text('Broker (RPi IP)', style: TextStyle(fontWeight: FontWeight.w500)),
          const SizedBox(height: 4),
          Row(
            children: [
              Expanded(
                flex: 2,
                child: TextField(
                  controller: _hostController,
                  decoration: const InputDecoration(
                    hintText: '192.168.1.100',
                    border: OutlineInputBorder(),
                    isDense: true,
                  ),
                  keyboardType: TextInputType.url,
                ),
              ),
              const SizedBox(width: 8),
              SizedBox(
                width: 72,
                child: TextField(
                  controller: _portController,
                  decoration: const InputDecoration(
                    hintText: '1883',
                    border: OutlineInputBorder(),
                    isDense: true,
                  ),
                  keyboardType: TextInputType.number,
                  inputFormatters: [FilteringTextInputFormatter.digitsOnly],
                ),
              ),
            ],
          ),
          const SizedBox(height: 12),
          FilledButton.icon(
            onPressed: _connecting || _mqtt.isConnected ? null : _connect,
            icon: _connecting
                ? const SizedBox(
                    width: 20,
                    height: 20,
                    child: CircularProgressIndicator(strokeWidth: 2),
                  )
                : Icon(_mqtt.isConnected ? Icons.link : Icons.wifi),
            label: Text(
              _connecting
                  ? 'Connecting...'
                  : _mqtt.isConnected
                      ? 'Connected'
                      : 'Connect to broker (RPi)',
            ),
          ),
          if (_mqtt.isConnected) ...[
            OutlinedButton(
              onPressed: () {
                _mqtt.disconnect();
                setState(() {});
              },
              child: const Text('Disconnect'),
            ),
            const SizedBox(height: 24),
            Text(
              'LED controls (GP2 & GP3 on Pico W)',
              style: Theme.of(context).textTheme.titleMedium,
            ),
            const SizedBox(height: 8),
            Card(
              child: SwitchListTile(
                title: const Text('LED 1 (GP2)'),
                subtitle: Text(_led0On ? 'On' : 'Off'),
                value: _led0On,
                onChanged: (on) => _setLed(0, on),
              ),
            ),
            Card(
              child: SwitchListTile(
                title: const Text('LED 2 (GP3)'),
                subtitle: Text(_led1On ? 'On' : 'Off'),
                value: _led1On,
                onChanged: (on) => _setLed(1, on),
              ),
            ),
            const SizedBox(height: 16),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text('Log', style: Theme.of(context).textTheme.titleSmall),
                if (_log.isNotEmpty)
                  TextButton(
                    onPressed: () => setState(() => _log.clear()),
                    child: const Text('Clear'),
                  ),
              ],
            ),
            ...(_log.reversed.take(20).map((line) => Padding(
                  padding: const EdgeInsets.symmetric(vertical: 2),
                  child: SelectableText(
                    line,
                    style: const TextStyle(fontFamily: 'monospace', fontSize: 12),
                  ),
                ))),
          ] else
            Padding(
              padding: const EdgeInsets.all(24),
              child: Text(
                'Enter your RPi IP (MQTT broker) and tap Connect. Pico W must be on the same WiFi and connected to the bridge on the RPi.',
                style: Theme.of(context).textTheme.bodyLarge?.copyWith(
                      color: Theme.of(context).colorScheme.onSurfaceVariant,
                    ),
                textAlign: TextAlign.center,
              ),
            ),
        ],
      ),
    );
  }
}
