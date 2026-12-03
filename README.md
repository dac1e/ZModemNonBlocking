# ZModemNonBlocking
Send and receive files via ZModem protocol while other tasks may still be perfomed. No RTOS required.

For API description refer to comments in ZReceiveSession.h class definition and ZSendSession.h class definition.

The library has been tested on

- Arduino Due

The library has a size of approximately 52KByte. That can be reduced to approximately 42KByte by 
setting -DZMODEM_LOG=false as compile option. This will disable the logging feature.

The following ZModem Management Options are not supported:

ZMCRC:  ( Transfer if different file CRC or length )  -> CRC and length not checked. File will always be transfered.
ZMCHNG: ( Change filename if destination exists )     -> File transfer will be skipped instead.