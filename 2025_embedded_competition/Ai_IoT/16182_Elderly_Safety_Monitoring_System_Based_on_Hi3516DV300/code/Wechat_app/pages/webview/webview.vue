<template>
    <web-view :src="webViewUrl"></web-view>
</template>

<script>
export default {
    data() {
        return {
            webViewUrl: ''
        };
    },
    onLoad(options) {
        this.webViewUrl = decodeURIComponent(options.url);
    }
};
</script>

<style>
web-view {
    width: 100%;
    height: 100vh;
}
</style>   