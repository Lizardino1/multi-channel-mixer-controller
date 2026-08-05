<template>
  <div class="button-container">
    <button class="motor-button" @click="showFormulacao()">
      Formulações
    </button>

     <button class="motor-button" @click='showCalibracao()'>
      Calibração
    </button>

     <button class="config-button" @click="showPinConfig()">
        <i class="fas fa-cog"></i>  
     </button>

     <button class="motor-button" @click='testamotores()'>
      Testar motores
    </button>

     <button class="motor-button" @click='paramotores()'>
      Parar Motores
    </button>

  </div>
</template>

<script>


const esp32IP = "192.168.1.174";
//const esp32IP = "192.168.18.173"; // Constante do IP adicionada
//const esp32IP = "192.168.0.170";

export default {
  
  name: 'MotorButton',

 methods: {

testamotores: async () => {
  try {
    // Exibe o popup informando que o teste foi iniciado
    alert("Teste dos motores iniciado!");

    const response = await fetch(`http://${esp32IP}/MotorTest`, {
      method: "GET",
      headers: {
        "Content-Type": "application/json",
      },
    });

    if (!response.ok) {
      throw new Error('Network response was not ok');
    }

  } catch (error) {
    console.error("Error Testing Motors:", error);
  }
},

paramotores: async () => {
      try {
          const response = await fetch(`http://${esp32IP}/MotorStop`, {
          method: "GET",
          headers: {
            "Content-Type": "application/json",
          },
        });

        if (!response.ok) {
          throw new Error('Network response was not ok');
        }
      console.log("Motores Parados!");
      alert("Motores parados!");
    } catch (error) {
        console.error("Error Stopping Motors:", error);
      }
},

showPinConfig() {
      this.$emit("showConfig");
},

showCalibracao() {
      this.$emit("showCalibracao");
},

showFormulacao() {
      this.$emit("showFormulations")
},

},
};
</script>

<style scoped>

.config-button {
  position: absolute;
  top: 10px;
  right: 10px;
  background: none;
  border: none;
  color: gray; /* Cor cinza */
  font-size: 1.5em; /* Ajuste o tamanho do ícone conforme necessário */
  cursor: pointer;
}

.config-button:hover {
  color: darkgray; /* Muda de cor ao passar o mouse */
}



.motor-button {
  padding: 12px 24px;
  font-size: 18px;
  cursor: pointer;
  border: none;
  border-radius: 8px;
  background: linear-gradient(135deg, #33cf86, #ade21a9c);
  color: white;
  box-shadow: 0 4px 10px rgba(0, 0, 0, 0.2);
  transition: background 0.3s, transform 0.2s;
  margin-top: 100px;
  margin-right: 10px;
}

.motor-button:hover {
  background: linear-gradient(135deg, #240101, #ff7e5f);
  transform: scale(1.05);
}

.motor-button:active {
  transform: scale(0.95);
}
</style>
