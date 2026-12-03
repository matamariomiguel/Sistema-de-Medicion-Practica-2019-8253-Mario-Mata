# Pruebas de aceptación

| ID | Prueba | Aprueba si | Observado | PASS/FAIL |
|---|---|---|---|---|
| PA-1 | Arranque | Bienvenida, temperatura válida y modo MANUAL en menos de 3 s | | |
| PA-2 | Teclear A, 1, 3, 5, # | El motor llega a 135° y el LCD lo muestra | | |
| PA-3 | Objeto a 50 cm durante 10 s | Lecturas entre 49 y 51 cm | | |
| PA-4 | Apuntar al vacío | `---` en el LCD y el sistema sigue respondiendo | | |
| PA-5 | Barrido con 3 objetos | Los 3 objetos aparecen en su ángulo, con ±5° | | |
| PA-6 | Mano bajo el umbral en ALARMA | Suena el tono y el LED se pone rojo; al alejarla, se apagan | | |
| PA-7 | Pulsar SW2 durante un barrido | El motor se detiene y entra en FALLA; RESET lo recupera | | |
