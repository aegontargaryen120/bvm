;;  Write the value 65 to memory at address 0
ldi $0, 0
ldi $1, 0
ldi $2, 65
trap

;; Read the value back and print it
ldi $0, 1
ldi $1, 0
prnt $2

halt
