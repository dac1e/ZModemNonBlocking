# ZModemNonBlocking
Send and receive files via ZModem protocol while other tasks may still be perfomed. No RTOS required.

For API description refer to comments in ZReceiveSession.h class definition and ZSendSession.h class definition.

The library was tested in combination with TeraTerm on:

- Arduino Due
- Arduino Giga

The library has a size of approximately 52KByte. That can be reduced to approximately 42KByte by 
setting -DZMODEM_LOG=false as compile option. This will disable the logging feature.

The following ZModem Management Options are not supported:

ZMCRC:  ( Transfer if different file CRC or length )  -> CRC and length not checked. File will always be transfered.
ZMCHNG: ( Change filename if destination exists )     -> File transfer will be skipped instead.

The library comes along with a quick and dirty demo RAM file system that is able to store up to 8 small files.
The RAM file system can be replaced by an own one. The interface class IWriteFileHandling
respectively IReadFileHandlng can be implemented by a custom class that maps the interface functions to a
different file system. In that case the type of global variable writeFileHandling in the ReceiverDemo respecively
readFileHandling in the SenderDemo must be replaced by the custom implementations.

It is recommended to run the demos along with TeraTerm, and to set ZmodemAuto=on in the file TERATERM.INI.

- ReceiverDemo:
  Start TeraTerm and connect it to Arduino Serial port.
  Reset the Arduino.
  Type the word 'upload' in the TeraTerm console. The Teraterm file selection dialog box should open, if
  ZmodemAuto=on. Otherwise you must open this dialog manually by the TeratermMenu.
  Pick e.g. 1..3 small (1KByte) files. That should take place within 3 minutes afer you have typed 'upload'.
  Press Ok. The upload will happen. The upload result will appear in the Teraterm console.
  
