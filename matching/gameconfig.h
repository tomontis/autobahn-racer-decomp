// GameConfig: the driving values of the configuration file, for dry road and rain (0x30 bytes): v[k - 1][w] is the line
// "-Wk: <number>", W = N (normal) or R (rain).
#ifndef GAMECONFIG_H
#define GAMECONFIG_H
struct GameConfig {
    int weather;            // +0x00 the column the world code reads (1 in rain)
    int failed;             // +0x04 1 until the file has been read
    float v[5][2];          // +0x08
    GameConfig(const char *path);                           // orig 0x427FB0
    ~GameConfig();
    void SetWeather(int w);
    float Value1() const;                                   // orig 0x428200 speed above which steering changes the speed
    float Value2() const;                                   // orig 0x428210 by how much, times the steering angle
    float Value3() const;                                   // orig 0x428220 the limit of a wheel's slip
    float Value4() const;                                   // orig 0x428230 braking per step
    float Value5() const;                                   // orig 0x428240 speed above which the steering gets weaker
};
#endif
