int main() {
    int a = 5;
    int b = 10;

    if (a < 10) {
        a++; 
        if (b >= a) {
            b = b - a; 
        } else {
            b = b + 1;
        }
    } else {
        a = 0; 
    }
}
