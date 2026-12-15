// S1: interno solo es visible dentro del bloque if.
// Correccion: imprimir interno dentro del bloque donde se declara.
main() {
    if (1 == 1) {
        int interno;
        interno = 5;
    }
    println(interno);
}
