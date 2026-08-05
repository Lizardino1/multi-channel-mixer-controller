<template>
  <div id="app">
    <div class="logo-container">
      <img alt="Logo Banga" src="./assets/logobanga.png" style="width: 150px; height: auto;">
    </div>

    <MotorButtons 
      @showFormulations="showFormulations = true"  
      @showConfig="showPinConfig = true" 
      @showCalibracao="showCalibracao = true"
    />

    <Config 
      v-if="showPinConfig"  
      :isVisible="showPinConfig" 
      @close="showPinConfig = false" 
    />

    <Formulations
      v-if="showFormulations" 
      :isVisible="showFormulations" 
      @close="showFormulations = false" 
    />

    <Calibracao 
      v-if="showCalibracao" 
      :isVisible="showCalibracao" 
      @close="showCalibracao = false" 
    />

  </div>
</template>

<script>
import MotorButtons from './components/MotorButton.vue';
import Formulations from './components/Formulations.vue';
import Config from './components/Config.vue';
import Calibracao from './components/Calibracao.vue';

export default {
  name: 'App',
  components: {
    MotorButtons,
    Formulations,
    Config,
    Calibracao,
  },
  data() {
    return {
      showFormulations: false,
      showPinConfig: false,
      showCalibracao: false,
    };
  },
};
</script>

<style>
body {
  margin: 0;
  height: 100vh;
  background-color: #f0f0f0;
}

.fade-enter-active, .fade-leave-active {
  transition: opacity 0.8s;
}

.fade-enter, .fade-leave-to {
  opacity: 0;
}

#app {
  font-family: Avenir, Helvetica, Arial, sans-serif;
  text-align: center;
  color: #2c3e50;
  height: 100vh;
  display: flex;
  flex-direction: column;
  justify-content: flex-start;
}

.logo-container {
  display: flex;
  justify-content: center;
  margin-top: 20px;
}
</style>
