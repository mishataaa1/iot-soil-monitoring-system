// Import AWS SDK v3 clients
import { DynamoDBClient } from "@aws-sdk/client-dynamodb";
// Use lib-dynamodb for easier interaction with JavaScript objects
import { DynamoDBDocumentClient, QueryCommand } from "@aws-sdk/lib-dynamodb";

// Initialize the DynamoDB Client
const client = new DynamoDBClient({});
const docClient = DynamoDBDocumentClient.from(client);

// Get the DynamoDB table name from environment variables, with a fallback
const TABLE_NAME = process.env.DYNAMODB_TABLE_NAME || "SensorDataTable";

export const handler = async (event) => {
    const T3_Lambda_request_received_time = new Date().toISOString(); // T3
    console.log("LAMBDA_EVENT_RECEIVED:", JSON.stringify(event, null, 2));
    console.log("T3_Lambda_request_received_time:", T3_Lambda_request_received_time);

    const deviceIdFromPath = event.pathParameters?.deviceID;

    if (!deviceIdFromPath) {
        console.log("Error: deviceID path parameter is missing from the event.");
        return {
            statusCode: 400,
            headers: {
                "Content-Type": "application/json",
                "Access-Control-Allow-Origin": "*" // Adjust CORS for production
            },
            body: JSON.stringify({ message: "Error: deviceID path parameter is missing." }),
        };
    }
    console.log("Received deviceID from path:", deviceIdFromPath);

    const queryParams = {
        TableName: TABLE_NAME,
        KeyConditionExpression: "device_id = :did",
        ExpressionAttributeValues: {
            ":did": deviceIdFromPath,
        },
        ScanIndexForward: false,
        Limit: 1,
    };
    console.log("DynamoDB Query Parameters:", JSON.stringify(queryParams));

    try {
        const T4_Lambda_pre_dynamo_query_time = new Date().toISOString(); // T4
        console.log("T4_Lambda_pre_dynamo_query_time:", T4_Lambda_pre_dynamo_query_time);

        const data = await docClient.send(new QueryCommand(queryParams));

        const T5_Lambda_post_dynamo_query_time = new Date().toISOString(); // T5
        console.log("T5_Lambda_post_dynamo_query_time:", T5_Lambda_post_dynamo_query_time);
        console.log("Data received from DynamoDB query:", JSON.stringify(data));

        let itemFromDynamoDB;

        if (data.Items && data.Items.length > 0) {
            itemFromDynamoDB = data.Items[0];
            console.log("Full item found in DynamoDB:", JSON.stringify(itemFromDynamoDB));
        } else {
            console.log("No items found in DynamoDB for device_id:", deviceIdFromPath);
        }

        if (itemFromDynamoDB && itemFromDynamoDB.payload) {

            const responseData = { ...itemFromDynamoDB.payload };


            // Добавяме останалите Lambda времеви маркери
            responseData.T3_Lambda_request_received_time = T3_Lambda_request_received_time;
            responseData.T4_Lambda_pre_dynamo_query_time = T4_Lambda_pre_dynamo_query_time;
            responseData.T5_Lambda_post_dynamo_query_time = T5_Lambda_post_dynamo_query_time;
    
            const T6_Lambda_response_sent_time = new Date().toISOString(); // T6
            responseData.T6_Lambda_response_sent_time = T6_Lambda_response_sent_time;

            console.log("SUCCESS: Returning extracted payload with all latency timestamps:", JSON.stringify(responseData));

            return {
                statusCode: 200,
                headers: {
                    "Content-Type": "application/json",
                    "Access-Control-Allow-Origin": "*"
                },
                body: JSON.stringify(responseData)
            };
        } else if (itemFromDynamoDB && !itemFromDynamoDB.payload) {
            console.log("NOT_FOUND_PAYLOAD: Item found, but 'payload' attribute is missing. Item:", JSON.stringify(itemFromDynamoDB));
            return { /* ... 404 response ... */ };
        } else {
            console.log("NOT_FOUND_ITEM: No data for device_id:", deviceIdFromPath);
            return { /* ... 404 response ... */ };
        }
    } catch (error) {
        console.error("ERROR_PROCESSING_REQUEST:", error);
        return { /* ... 500 response ... */ };
    }
};
