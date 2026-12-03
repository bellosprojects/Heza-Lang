const DOCS_FULL = {
    "Basico": [
        {
            "name": "Comentarios",
            "description": "Notas para quien lee el programa; el intérprete las ignora."
        },
        {
            "name": "Variables",
            "description": "Asigna nombres a números, textos, booleanos y otros valores del runtime."
        },
        {
            "name": "Valores",
            "description": "Tipos de dato disponibles, valores especiales y conjunto vacío."
        },
        {
            "name": "Conversiones",
            "description": "Convierte valores entre los tipos admitidos por el runtime."
        },
        {
            "name": "Salida",
            "description": "Escribe valores en la salida estándar con Sys.out."
        },
        {
            "name": "Entrada",
            "description": "Lee texto desde la entrada estándar y lo asigna a variables."
        },
        {
            "name": "Funciones",
            "description": "Declara funciones de expresión o bloques reutilizables; las funciones pueden usarse como valores."
        },
        {
            "name": "Funcion Pura",
            "description": "Declara una función matemática como una expresión."
        },
        {
            "name": "Funcion Trozos",
            "description": "Define resultados distintos según condiciones, con un valor por defecto."
        },
        {
            "name": "Operadores",
            "description": "Operadores numéricos, lógicos, relacionales y de conjuntos disponibles."
        }
    ],
    "Control": [
        {
            "name": "Condicionales",
            "description": "Ejecuta instrucciones según una condición."
        },
        {
            "name": "Bucle While",
            "description": "Repite un bloque mientras su condición sea verdadera."
        }
    ],
    "Estructuras": [
        {
            "name": "Objetos",
            "description": "Agrupa atributos en valores que se pueden crear, consultar y modificar."
        },
        {
            "name": "Referencias",
            "description": "Guarda una expresión que se evalúa cuando se consulta la referencia."
        },
        {
            "name": "Listas",
            "description": "Crea listas mutables, accede por índice, cambia elementos y agrega valores."
        },
        {
            "name": "Algebra Lineal",
            "description": "Opera con vectores y matrices representados mediante tuplas anidadas."
        }
    ],
    "Conjuntos": [
        {
            "name": "Conjuntos Extension",
            "description": "Crea conjuntos finitos enumerando sus elementos."
        },
        {
            "name": "Rangos",
            "description": "Crea conjuntos finitos de números con límites inclusivos y paso opcional."
        },
        {
            "name": "Bucle For",
            "description": "Recorre conjuntos, listas y tuplas finitos con el cuantificador de iteración."
        },
        {
            "name": "Filtros",
            "description": "Conserva los elementos de un conjunto finito que cumplen una condición."
        },
        {
            "name": "Mapeo",
            "description": "Transforma los elementos de un conjunto finito, opcionalmente aplicando un filtro."
        }
    ],
    "Funciones integradas": [
        {
            "name": "Matematicas",
            "description": "Funciones circulares e hiperbólicas, sus inversas y otras funciones numéricas."
        },
        {
            "name": "Utiles",
            "description": "Funciones de colecciones, aleatoriedad, conversiones de ángulo, teclado y pausas."
        },
        {
            "name": "Texto",
            "description": "Funciones globales para buscar, extraer, transformar, dividir y unir textos."
        }
    ],
    "Cálculo simbólico": [
        {
            "name": "Variables Simbolicas",
            "description": "Crea escalares simbólicos, deriva y simplifica expresiones, y calcula gradientes y divergencias."
        }
    ]
};

export { DOCS_FULL };

export async function getCode(name) {
    const path = `../documentation/${name}.hz`;
    const response = await fetch(path);
    if (!response.ok) {
        throw new Error(`No se pudo cargar la documentación "${name}" (${response.status})`);
    }
    return response.text();
}
