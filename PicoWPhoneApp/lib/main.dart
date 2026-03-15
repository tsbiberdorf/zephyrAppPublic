import 'package:flutter/material.dart';
import 'screens/home_screen.dart';

void main() {
  runApp(const PicoWPhoneApp());
}

class PicoWPhoneApp extends StatelessWidget {
  const PicoWPhoneApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Pico W Phone App',
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(seedColor: Colors.teal),
        useMaterial3: true,
      ),
      home: const HomeScreen(),
    );
  }
}
