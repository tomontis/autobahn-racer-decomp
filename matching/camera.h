// Camera: a scene node with a projection (0x158 bytes). Needs Node (node.h) before it.
// game.cpp and car.cpp call it CameraNode (the name is part of static variables' names, which decide where they lie).
#ifndef CAMERA_H
#define CAMERA_H
struct Frustum;
struct Camera : Node {
    Frustum *frustum;       // +0x134
    float znear;            // +0x138
    float zfar;             // +0x13C
    int perspective;        // +0x140
    float left;             // +0x144
    float right;            // +0x148
    float top;              // +0x14C
    float bottom;           // +0x150
    float zoom;             // +0x154 1/tan(fov/2)
    float GetNear() const { return znear; }
    float GetFar() const { return zfar; }
    float GetLeft() const { return left; }
    float GetRight() const { return right; }
    float GetTop() const { return top; }
    float GetBottom() const { return bottom; }
    float GetZoom() const { return zoom; }
    Camera();                                               // orig 0x45F450
    ~Camera();                                              // orig 0x45F5C0
    void Update();                                          // orig 0x45F730
    void SetPerspective(int on);
    void SetNear(float n);                                  // orig 0x45F610
    void SetFar(float f);                                   // orig 0x45F650
    void SetLeft(float v);
    void SetRight(float v);
    void SetTop(float v);
    void SetBottom(float v);
    void SetZoom(float z);                                  // orig 0x45F700
    int Render(Device *dev, Node *camera);
};
#endif
