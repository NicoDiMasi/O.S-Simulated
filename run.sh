#!/bin/bash

# Requisitos: tener instalado gnome-terminal (sudo apt install gnome-terminal)

#Colours
greenColour="\e[0;32m\033[1m"
endColour="\033[0m\e[0m"
redColour="\e[0;31m\033[1m"
blueColour="\e[0;34m\033[1m"
yellowColour="\e[0;33m\033[1m"
purpleColour="\e[0;35m\033[1m"
turquoiseColour="\e[0;36m\033[1m"
grayColour="\e[0;37m\033[1m"

echo -e "\n${yellowColour}[+]${endColour} ${purpleColour}Cuantas instancias de worker queres abrir?${endColour} "
read $instancias

echo -e "\n${yellowColour}[+]${endColour} ${purpleColour}Compilando${endColour} ${greenColour}master${endColour}"

cd /home/utnso/Desktop/tp-2025-2c-Kernelitos/master
make clean 1>/dev/null

if !(make 2>output 1>/dev/null); then
    echo -e "${redColour}\n\n[!] Error en la compilacion de master, error en el archivo${endColour} ${blueColour}output${endColour}\n\n"
    cat output
    rm output
    exit 1
fi

rm output

echo -e "\n${yellowColour}[+]${endColour} ${greenColour}Master compilado${endColour}"

gnome-terminal -- bash -c "./bin/master; exec bash"

#=======================================================================================================================================

echo -e "\n${yellowColour}[+]${endColour} ${purpleColour}Compilando${endColour} ${greenColour}storage${endColour}"

cd /home/utnso/Desktop/tp-2025-2c-Kernelitos/storage
make clean 1>/dev/null

if !(make 2>output 1>/dev/null); then
    echo -e "${redColour}\n\n[!] Error en la compilacion de storage, error en el archivo${endColour} ${blueColour}output${endColour}\n\n"
    cat output
    rm output
    exit 1
fi

rm output

echo -e "\n${yellowColour}[+]${endColour} ${greenColour}Storage compilado${endColour}"

gnome-terminal -- bash -c "./bin/storage; exec bash"

sleep 0.1

#=======================================================================================================================================

echo -e "\n${yellowColour}[+]${endColour} ${purpleColour}Compilando${endColour} ${greenColour}worker${endColour}"

cd /home/utnso/Desktop/tp-2025-2c-Kernelitos/worker
make clean 1>/dev/null

if !(make 2>output 1>/dev/null); then
    echo -e "${redColour}\n\n[!] Error en la compilacion de worker, error en el archivo${endColour} ${blueColour}output${endColour}\n\n"
    cat output
    rm output
    exit 1
fi

rm output

echo -e "\n${yellowColour}[+]${endColour} ${greenColour}Worker compilado${endColour}"
for ((i=1; i<=instancias; i++)); do
    gnome-terminal -- bash -c "./bin/worker; exec bash"
    sleep 0.1
done

#=======================================================================================================================================

echo -e "\n${yellowColour}[+]${endColour} ${purpleColour}Compilando${endColour} ${greenColour}query_control${endColour}"

cd /home/utnso/Desktop/tp-2025-2c-Kernelitos/query_control
make clean 1>/dev/null

if !(make 2>output 1>/dev/null); then
    echo -e "${redColour}\n\n[!] Error en la compilacion de query_control${endColour}\n\n"
    cat output
    rm output
    exit 1
fi

rm output

echo -e "\n${yellowColour}[+]${endColour} ${greenColour}Query_control compilado${endColour}"

gnome-terminal -- bash -c "./bin/query_control; exec bash"