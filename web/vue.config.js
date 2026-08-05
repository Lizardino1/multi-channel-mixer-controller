const { defineConfig } = require('@vue/cli-service');
const webpack = require('webpack');

module.exports = defineConfig({
  transpileDependencies: true,
  configureWebpack: {
    plugins: [
      new webpack.DefinePlugin({
        __VUE_PROD_HYDRATION_MISMATCH_DETAILS__: 'false',
      }),
    ],
  },
    devServer: {
      proxy: {
        "/api": {
          target: "http://192.168.1.173", // IP do ESP32
          changeOrigin: true,
          pathRewrite: { "^/api": "" },
        },
      },
    },
  
});
