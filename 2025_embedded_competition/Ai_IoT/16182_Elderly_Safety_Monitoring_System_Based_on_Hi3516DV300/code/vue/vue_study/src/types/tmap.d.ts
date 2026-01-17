declare namespace TMap {
    class Map {
        constructor(dom: HTMLElement, options: MapOptions);
        destroy(): void;
    }

    class LatLng {
        constructor(lat: number, lng: number);
    }

    class MarkerStyle {
        constructor(options: MarkerStyleOptions);
    }

    class MultiMarker {
        constructor(options: MultiMarkerOptions);
        destroy(): void;
    }

    interface MapOptions {
        center: LatLng;
        zoom: number;
        pitch?: number;
        rotation?: number;
    }

    interface MarkerStyleOptions {
        width: number;
        height: number;
        src: string;
        anchor?: { x: number; y: number };
    }

    interface MultiMarkerOptions {
        map: Map;
        styles: { [key: string]: MarkerStyle };
        geometries: Array<{
            id: string;
            styleId: string;
            position: LatLng;
            properties?: Record<string, any>;
        }>;
    }
}