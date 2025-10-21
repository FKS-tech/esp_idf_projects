idf_component_register(SRCS "mqtt_protocol.cpp"
                    INCLUDE_DIRS "."
	    	    REQUIRES esp_wifi mqtt
	    	    PRIV_REQUIRES esp_driver_gpio)
