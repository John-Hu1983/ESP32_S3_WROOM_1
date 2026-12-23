#ifndef _JOHNGAO_BOARD_H_
#define _JOHNGAO_BOARD_H_

#include "wifi_board.h"

class JohnGaoBoard : public WifiBoard {
public:
    /*
    brief : Initialize the JohnGao board and its board support package.
    argu in: None.
    argu out: None.
    */
    JohnGaoBoard();

    /*
    brief : Get the shared audio codec for I2S output and PDM input.
    argu in: None.
    argu out: Non-owning pointer to the audio codec.
    */
    AudioCodec* GetAudioCodec() override;
};

#endif
