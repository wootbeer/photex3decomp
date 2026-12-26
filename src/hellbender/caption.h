/* A window's caption. ours: what it was for; only its display window is found */
class CTRIWnd;
class CCaption : public CObject
{
public:
    int first, second;
    CTRIWnd *child;
    int value;

    CCaption();
    void set(CTRIWnd *child, int number);
    virtual void draw();
    virtual int getValue();
    virtual void setValue(int value);
};
