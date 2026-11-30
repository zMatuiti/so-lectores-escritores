#!/bin/sh
# Ejecuta E1 (correccion y prioridades) y E2 (costo de sincronizacion).
# Uso: ./experimentos.sh [repeticiones]   (por defecto 5)
# Resultados en resultados/: e1.csv, e2.csv, resumen.md, fragmentos.txt
# Si alguna ejecucion de ./rw falla (correcto=NO, politica_ok=NO, error o
# senal), el script se detiene con codigo 1 y muestra esa salida.
set -eu

REP=${1:-5}
OUT=resultados
mkdir -p "$OUT"
make -s

CONFIGS_E1="1 1 20 500 500
6 2 100 200 500
2 6 100 500 200
8 8 100 0 0
8 1 200 1000 100"
# en E2 la configuracion sin pausas usa K = 10000
CONFIGS_E2=$(echo "$CONFIGS_E1" | sed 's/^8 8 100 0 0$/8 8 10000 0 0/')

CLAVES="version_final doble_version_final inconsistencias solapamientos max_lectoras_simultaneas \
pared_ms cpu_ms espera_lectoras_promedio_us espera_lectoras_maxima_us \
espera_escritoras_promedio_us espera_escritoras_maxima_us correcto politica_ok violaciones evidencia \
fallos_ocupado fallos_escritoras_esperando fallos_cas"

VARIANTES="cond:lectores cond:escritores cond:fifo atomic:escritores"

# ejecuta ./rw dejando su salida en SALIDA; si falla, detiene el script
correr() {
    estado=0
    SALIDA=$(./rw "$@" 2>&1) || estado=$?
    if [ "$estado" -ne 0 ]; then
        printf 'error: ./rw %s termino con codigo %s\n%s\n' "$*" "$estado" "$SALIDA" >&2
        exit 1
    fi
}

# agrega a un csv la salida clave=valor de una ejecucion
fila() { # archivo exp rep modo politica L E K dl de [notraza]
    archivo=$1 exp=$2 rep=$3; shift 3
    correr "$@"
    printf '%s\n' "$SALIDA" | awk -F= -v claves="$CLAVES" \
        -v pre="$exp,$1,$2,$3,$4,$5,$6,$7,$rep" '
        NF == 2 { v[$1] = $2 }
        END {
            n = split(claves, c, " "); linea = pre
            for (i = 1; i <= n; i++) linea = linea "," ((c[i] in v) ? v[c[i]] : "-")
            print linea
        }' >> "$archivo"
}

cabecera="experimento,modo,politica,L,E,K,dur_lec_us,dur_esc_us,rep,$(echo $CLAVES | tr ' ' ',')"

# los ciclos leen de un heredoc (no de un pipe) para que exit detenga el script
echo "E1: $REP repeticiones por caso" >&2
echo "$cabecera" > "$OUT/e1.csv"
while read -r l e k dl de; do
    for v in $VARIANTES; do
        for r in $(seq "$REP"); do
            fila "$OUT/e1.csv" E1 "$r" "${v%%:*}" "${v#*:}" "$l" "$e" "$k" "$dl" "$de"
        done
    done
done <<EOF
$CONFIGS_E1
EOF

echo "E2: politica escritores, notraza" >&2
echo "$cabecera" > "$OUT/e2.csv"
while read -r l e k dl de; do
    for m in cond atomic; do
        for r in $(seq "$REP"); do
            fila "$OUT/e2.csv" E2 "$r" "$m" escritores "$l" "$e" "$k" "$dl" "$de" notraza
        done
    done
done <<EOF
$CONFIGS_E2
EOF

echo "fragmentos de traza para el anexo" >&2
: > "$OUT/fragmentos.txt"
export RW_FRAGMENTO=1
for caso in "lectores 8 1 200 1000 100" "escritores 2 6 100 500 200" "fifo 6 2 100 200 500"; do
    # shellcheck disable=SC2086
    correr cond $caso
    {
        echo "### ./rw cond $caso"
        printf '%s\n' "$SALIDA" | grep -E '^( |fragmento|politica_ok|evidencia)'
        echo
    } >> "$OUT/fragmentos.txt"
done
unset RW_FRAGMENTO

# resumen: E1 agrupa por caso; E2 promedia las repeticiones
awk -F, '
FNR == 1 { for (i = 1; i <= NF; i++) col[$i] = i; next }
function g(k) { return $(col[k]) }
function prom(s, n) { return n ? sprintf("%.1f", s / n) : "-" }
FILENAME ~ /e1/ {
    key = g("modo") " " g("politica") " | " g("L") " " g("E") " " g("K") " " g("dur_lec_us") " " g("dur_esc_us")
    if (!(key in n1)) orden1[++m1] = key
    n1[key]++
    if (g("correcto") == "SI") ok1[key]++
    if (g("politica_ok") == "SI") pol1[key]++
    if (g("politica_ok") != "-") traza1[key] = 1
    ev1[key] += g("evidencia"); ocu1[key] += g("fallos_ocupado")
    esp1[key] += g("fallos_escritoras_esperando"); cas1[key] += g("fallos_cas")
    next
}
{
    key = g("modo") " | " g("L") " " g("E") " " g("K") " " g("dur_lec_us") " " g("dur_esc_us")
    if (!(key in n2)) orden2[++m2] = key
    n2[key]++
    split("pared_ms cpu_ms espera_lectoras_promedio_us espera_lectoras_maxima_us espera_escritoras_promedio_us espera_escritoras_maxima_us max_lectoras_simultaneas fallos_ocupado fallos_escritoras_esperando fallos_cas", k2, " ")
    for (i = 1; i <= 10; i++) s2[key, i] += g(k2[i])
    if (g("correcto") == "SI") ok2[key]++
}
END {
    print "## E1: correccion y prioridades\n"
    print "| variante | L E K dl de | correcto | politica_ok | evidencia prom | fallos ocupado / esc. esperando / CAS (prom) |"
    print "|---|---|---|---|---|---|"
    for (i = 1; i <= m1; i++) {
        k = orden1[i]; split(k, p, " \\| ")
        atom = (p[1] ~ /^atomic/)
        printf "| %s | %s | %d/%d | %s | %s | %s |\n", p[1], p[2], ok1[k], n1[k],
            (k in traza1) ? (pol1[k] + 0) "/" n1[k] : "-",
            (k in traza1) ? prom(ev1[k], n1[k]) : "-",
            atom ? prom(ocu1[k], n1[k]) " / " prom(esp1[k], n1[k]) " / " prom(cas1[k], n1[k]) : "-"
    }
    print "\n## E2: politica escritores, notraza (promedios)\n"
    print "| modo | L E K dl de | correcto | pared ms | cpu ms | espera L prom/max us | espera E prom/max us | max L simult | fallos ocupado / esc. esperando / CAS |"
    print "|---|---|---|---|---|---|---|---|---|"
    for (i = 1; i <= m2; i++) {
        k = orden2[i]; split(k, p, " \\| "); n = n2[k]
        printf "| %s | %s | %d/%d | %s | %s | %s / %s | %s / %s | %s | %s |\n", p[1], p[2], ok2[k], n,
            prom(s2[k,1], n), prom(s2[k,2], n), prom(s2[k,3], n), prom(s2[k,4], n),
            prom(s2[k,5], n), prom(s2[k,6], n), prom(s2[k,7], n),
            (p[1] == "atomic") ? prom(s2[k,8], n) " / " prom(s2[k,9], n) " / " prom(s2[k,10], n) : "-"
    }
}' "$OUT/e1.csv" "$OUT/e2.csv" > "$OUT/resumen.md"

echo "listo: $OUT/resumen.md" >&2
