const { defineConfig } = require('@vue/cli-service');
const webpack = require('webpack');

module.exports = defineConfig({
  transpileDependencies: true,
  filenameHashing: true,
  productionSourceMap: false,
  configureWebpack: {
    plugins: [
      new webpack.DefinePlugin({
        __VUE_PROD_HYDRATION_MISMATCH_DETAILS__: 'false',
      }),
    ],
  },
  devServer: {
    proxy: {
      '/api': {
        target: process.env.VUE_APP_DEV_GATEWAY || 'http://192.168.4.1',
        changeOrigin: true,
      },
    },
  },
});
